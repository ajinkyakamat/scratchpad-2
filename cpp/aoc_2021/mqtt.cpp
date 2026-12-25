/*
APSL MQTT single-file implementation experiment (C++20, MQTT 3.1.1).

Build from repository root:
  c++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -Ulinux \
    -Ipackages/core/include -Ipackages/net/include \
    experiments/mqtt-client/main.cpp -o /tmp/apsl-mqtt
  /tmp/apsl-mqtt                         # deterministic protocol tests
  /tmp/apsl-mqtt --broker 1883           # Linux loopback demonstration

The design authority is docs/MQTT_DESIGN.md on the devel-derived
experiment/core-coro-web-integration branch. This translation unit keeps the
client, wire machinery, Linux adapter, example and tests together for review.
It does not replace the earlier low-level apsl::net::mqtt wire helpers.

Application contract:
 * Client consumes a manifest of publish/subscribe declarations and owns every
   queue, packet ID, handshake and coroutine. PublisherView borrows the client.
 * Topic<template, Components...> uses explicit topic_component<T> opt-in;
   placeholders occupy whole levels, substitute in declaration order, and
   become '+' in subscription filters. MQTT '+'/'#' filters are also accepted.
 * codec<T> explicitly encodes/decodes domain objects. MQTT never knows fields
   or a representation. Decode failure never invokes an application handler.
 * QoS is PER MESSAGE. publish_qos0/1 return bounded local admission status;
   publish_qos2 returns a move-only completion object supporting co_await.
   PUBCOMP means completion of this client/broker exchange, not completion of
   a subscriber's business operation. Retain is per publish, including Will.
 * run() starts one client-owned apsl::core::coro fixed-frame Task. Its borrowed
   Runner is driven by the application's same-thread scheduler. No publish
   call resumes protocol work. No implicit cross-thread support or heap fallback.
 * on_ready receives NewSession/ResumedSession only after all SUBACKs grant the
   requested contract. Lifecycle uses callbacks, not public connection polling.
 * Fresh identity, credentials and typed Will values are requested per CONNECT.
   Persistent sessions require stable identity and preserve in-memory QoS state.
   They are not durable storage: destruction/process loss discards client state.
 * on_disconnected returns stop, reconnect_now, reconnect_after, or reconnect_when.
   Backoff, jitter and credential-refresh policy belong to the application.
 * fail_immediately or buffer_offline<N> determines admission before readiness.
   Every packet, queued publish, incoming QoS2 transaction and completion has
   a compile-time bound. Exhaustion is explicit; control traffic has its own
   bounded lane. Accepted data is copied before returning to the application.
 * disconnect(timeout) closes admission, drains accepted queued/in-flight work,
   sends DISCONNECT, closes transport, and calls on_disconnected. The live
   client/views may reconnect. Timeout callback returns extend_drain or
   close_transport. Destruction closes abruptly without sending DISCONNECT.
 * Awaiter destruction detaches observation, not the accepted publish. Client
   must outlive views, completions, awaiting application tasks and Runner.
 * Fragmented/coalesced reads and short writes preserve framing. An oversized
   or malformed frame closes the connection. Each scheduler slice has a fixed
   work budget. Timers use monotonic milliseconds and remain active while I/O
   is blocked. QoS retransmission is on reconnect, not periodic on a live link.
 * On lost broker session, QoS1/unacknowledged QoS2 PUBLISH can be replayed.
   QoS2 already advanced to PUBREL completes with session_lost: replaying it as
   a new transaction could repeat an operation previously delivered by broker.

Implemented scope: MQTT 3.1.1 TCP, QoS0/1/2 both directions, retained publish,
wildcard subscriptions, typed codecs/components/Will, username/password,
ephemeral/persistent sessions, reconnect, keepalive and bounded disconnect.
Transport is a template parameter; the supplied production adapter uses APSL
Linux IPv4 sockets. TLS, DNS, MQTT5, coroutine subscription handlers, durable
sessions and runtime subscribe/unsubscribe are not exposed by this experiment.
Codecs/providers/handlers must be nonblocking; handlers take owned domain
values and must not destroy the client while a scheduler slice is running.

Protocol reference:
https://docs.oasis-open.org/mqtt/mqtt/v3.1.1/os/mqtt-v3.1.1-os.html
*/

#include <apsl/core/coro.hpp>
#include <apsl/core/expected.hpp>
#include <apsl/core/fixed_string.hpp>
#include <apsl/net/linux/socket.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <chrono>
#include <concepts>
#include <coroutine>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <span>
#include <string_view>
#include <thread>
#include <tuple>
#include <utility>
#include <variant>

namespace apsl::mqtt {
using Bytes = std::span<const std::byte>;
using Output = std::span<std::byte>;
using Millis = std::chrono::milliseconds;
using Time = std::chrono::steady_clock::time_point;
using core::expected;
using core::unexpected;

enum class Error { offline, draining, full, invalid_value, too_large,
                   connection_lost, session_lost, cancelled };
template<class T> struct codec; // Explicit protocol opt-in, no ADL.
template<class T> struct topic_component; // view(T), max_size.
template<class T> concept TopicComponent = requires(const T& value) {
    { topic_component<T>::view(value) } -> std::convertible_to<std::string_view>;
    topic_component<T>::max_size;
};

// MQTT UTF-8 validity, including U+0000, surrogates and overlong sequences.
constexpr bool utf8(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const auto a = static_cast<unsigned char>(s[i++]);
        if (a == 0) return false;
        if (a < 0x80) continue;
        unsigned count = 0, cp = 0, minimum = 0;
        if (a >= 0xc2 && a <= 0xdf) { count = 1; cp = a & 31U; minimum = 0x80; }
        else if (a >= 0xe0 && a <= 0xef) { count = 2; cp = a & 15U; minimum = 0x800; }
        else if (a >= 0xf0 && a <= 0xf4) { count = 3; cp = a & 7U; minimum = 0x10000; }
        else return false;
        if (s.size() - i < count) return false;
        while (count--) {
            auto b = static_cast<unsigned char>(s[i++]);
            if ((b & 0xc0U) != 0x80U) return false;
            cp = (cp << 6U) | (b & 63U);
        }
        if (cp < minimum || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
            return false;
    }
    return true;
}
constexpr std::size_t find_char(std::string_view s, char value, std::size_t start = 0) {
    for (std::size_t i = start; i < s.size(); ++i) if (s[i] == value) return i;
    return s.npos;
}
constexpr bool has_any(std::string_view s, std::string_view chars) {
    for (char c : s) for (char v : chars) if (c == v) return true;
    return false;
}
constexpr bool topic_name(std::string_view s) {
    return !s.empty() && s.size() <= 65535 && utf8(s) &&
           !has_any(s, "+#");
}
constexpr bool filter_name(std::string_view s) {
    if (s.empty() || s.size() > 65535 || !utf8(s)) return false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '+' && s[i] != '#') continue;
        if (i && s[i - 1] != '/') return false;
        if (s[i] == '#' && i + 1 != s.size()) return false;
        if (s[i] == '+' && i + 1 != s.size() && s[i + 1] != '/') return false;
    }
    return true;
}
bool matches(std::string_view filter, std::string_view topic) {
    if (!topic.empty() && topic.front() == '$' &&
        (filter.front() == '+' || filter.front() == '#')) return false;
    for (;;) {
        auto f = filter.find('/'), t = topic.find('/');
        auto level = filter.substr(0, f);
        if (level == "#") return true;
        if (level != "+" && level != topic.substr(0, t)) return false;
        if (t == topic.npos)
            return f == filter.npos || filter.substr(f + 1) == "#";
        if (f == filter.npos) return false;
        filter.remove_prefix(f + 1); topic.remove_prefix(t + 1);
    }
}

template<core::FixedString Pattern, TopicComponent... Components>
struct Topic {
    static constexpr auto pattern = Pattern;
    static constexpr std::size_t component_count = sizeof...(Components);
    using component_tuple = std::tuple<Components...>;
    static consteval bool valid_pattern() {
        auto s = Pattern.view(); std::size_t count = 0;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '}') return false;
            if (s[i] != '{') continue;
            if (i && s[i - 1] != '/') return false;
            auto end = find_char(s, '}', i + 1);
            if (end == s.npos || end == i + 1 ||
                has_any(s.substr(i + 1, end - i - 1), "{/+#") ||
                (end + 1 < s.size() && s[end + 1] != '/')) return false;
            ++count; i = end;
        }
        return count == component_count && !s.empty() && utf8(s);
    }
    static_assert(valid_pattern(), "Placeholders must be named whole levels with typed components");
    static auto render(const component_tuple& values, std::span<char> out)
        -> expected<std::size_t, Error> {
        std::array<std::string_view, component_count> parts{};
        std::apply([&](const auto&... v) {
            std::size_t index = 0;
            ((parts[index++] = topic_component<std::remove_cvref_t<decltype(v)>>::view(v)), ...);
        }, values);
        constexpr std::array<std::size_t, component_count> limits{topic_component<Components>::max_size...};
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (parts[i].empty() || parts[i].size() > limits[i] || !utf8(parts[i]) ||
                parts[i].find_first_of("/+#") != parts[i].npos)
                return unexpected(Error::invalid_value);
        std::size_t used = 0, part = 0;
        for (std::size_t i = 0; i < Pattern.size(); ++i) {
            if (Pattern[i] == '{') {
                auto v = parts[part++];
                if (v.size() > out.size() - used) return unexpected(Error::too_large);
                std::copy(v.begin(), v.end(), out.begin() + static_cast<std::ptrdiff_t>(used));
                used += v.size(); i = find_char(Pattern.view(), '}', i);
            } else {
                if (used == out.size()) return unexpected(Error::too_large);
                out[used++] = Pattern[i];
            }
        }
        if (!topic_name({out.data(), used})) return unexpected(Error::invalid_value);
        return used;
    }
    static constexpr auto filter() {
        std::array<char, Pattern.size()> out{}; std::size_t used = 0;
        for (std::size_t i = 0; i < Pattern.size(); ++i) {
            if (Pattern[i] == '{') { out[used++] = '+'; i = find_char(Pattern.view(), '}', i); }
            else out[used++] = Pattern[i];
        }
        return std::pair{out, used};
    }
};

template<class TopicType, class Payload> struct PublishDeclaration {
    using topic = TopicType; using payload = Payload;
    static constexpr bool subscription = false;
    static_assert(!has_any(TopicType::pattern.view(), "+#"));
};
template<class TopicType, class Payload, unsigned QoS, class Handler>
struct SubscribeDeclaration {
    using topic = TopicType; using payload = Payload;
    static constexpr bool subscription = true;
    static constexpr unsigned qos = QoS;
    static_assert(QoS <= 2);
    static constexpr auto filter_data = TopicType::filter();
    static constexpr std::string_view filter{filter_data.first.data(), filter_data.second};
    static_assert(filter_name(filter));
    Handler handler;
};
template<class T, class P> auto publish() { return PublishDeclaration<T, P>{}; }
template<class T, class P, unsigned Q, class H> auto subscribe(H h) {
    return SubscribeDeclaration<T, P, Q, H>{std::move(h)};
}

struct fail_immediately { static constexpr std::size_t capacity = 0; };
template<std::size_t N> struct buffer_offline { static constexpr auto capacity = N; };
struct ephemeral_session { static constexpr bool persistent = false; };
struct persistent_session { static constexpr bool persistent = true; };
struct NewSession {};
struct ResumedSession {};
using SessionState = std::variant<NewSession, ResumedSession>;
struct AuthenticationFailed { std::uint8_t code; };
struct ProtocolRejected { std::uint8_t code; };
struct TransportError { net::Error error; };
struct SubscriptionRejected { std::size_t declaration; std::uint8_t granted; };
struct KeepAliveTimeout {};
struct RemoteClosed {};
struct MalformedPacket {};
struct ResourceExhausted {};
struct HandshakeTimeout {};
struct GracefulDisconnect {};
struct DisconnectTimeout {};
using DisconnectReason = std::variant<AuthenticationFailed, ProtocolRejected,
    TransportError, SubscriptionRejected, KeepAliveTimeout, RemoteClosed,
    MalformedPacket, ResourceExhausted, HandshakeTimeout, GracefulDisconnect,
    DisconnectTimeout>;
struct stop {};
struct reconnect_now {};
struct reconnect_after { Millis delay; };
struct reconnect_when { bool (*ready)(void*); void* context; };
using Recovery = std::variant<stop, reconnect_now, reconnect_after, reconnect_when>;
struct close_transport {};
struct extend_drain { Millis duration; };
using DrainAction = std::variant<close_transport, extend_drain>;
struct Credentials { std::string_view username; Bytes password; bool enabled = false; };
struct Identity { std::string_view value; };
struct NoWill {};
template<class TopicType, class Payload, unsigned Q, class Provider> struct Will {
    static_assert(Q <= 2);
    using topic = TopicType; using payload = Payload;
    static constexpr unsigned qos = Q;
    Provider provider; bool retain;
};
// Provider returns pair<topic::component_tuple, Payload>; no publish operation.
template<class TopicType, class Payload, unsigned Q = 0, class Provider>
auto will(Provider provider, bool retain = false) {
    return Will<TopicType, Payload, Q, Provider>{std::move(provider), retain};
}
template<class Id, class Auth, class Ready, class Disconnected, class Timeout,
         class Offline = fail_immediately, class Session = ephemeral_session,
         class WillType = NoWill>
struct Config {
    Id identity; Auth credentials; Ready on_ready; Disconnected on_disconnected;
    Timeout on_disconnect_timeout;
    Offline offline{}; Session session{}; WillType will{};
    std::uint16_t keepalive_seconds = 30;
    Millis handshake_timeout{5000};
};

namespace detail {
inline core::coro::StaticPool<8, 1024> frames;
using Task = core::coro::Task<1024, frames>;
constexpr std::size_t packet_limit = 2048;
struct Packet {
    std::array<std::byte, packet_limit> bytes{}; std::size_t size = 0;
};
struct Builder {
    Packet packet; bool ok = true;
    Builder() { packet.size = 5; } // Reserve maximum fixed header, compact at finish.
    void byte(unsigned v) {
        if (packet.size == packet.bytes.size()) { ok = false; return; }
        packet.bytes[packet.size++] = static_cast<std::byte>(v);
    }
    void u16(unsigned v) { byte(v >> 8U); byte(v & 255U); }
    void data(Bytes b) {
        if (b.size() > packet.bytes.size() - packet.size) { ok = false; return; }
        if (!b.empty()) std::memcpy(packet.bytes.data() + packet.size, b.data(), b.size());
        packet.size += b.size();
    }
    void string(std::string_view s) {
        if (s.size() > 65535 || !utf8(s)) { ok = false; return; }
        u16(static_cast<unsigned>(s.size())); data(std::as_bytes(std::span{s.data(), s.size()}));
    }
    void binary(Bytes b) {
        if (b.size() > 65535) { ok = false; return; }
        u16(static_cast<unsigned>(b.size())); data(b);
    }
    expected<Packet, Error> finish(unsigned header) {
        if (!ok) return unexpected(Error::too_large);
        auto n = packet.size - 5; std::array<std::byte, 5> h{};
        h[0] = static_cast<std::byte>(header); std::size_t used = 1;
        do { auto digit = n % 128; n /= 128;
             h[used++] = static_cast<std::byte>(digit | (n ? 128 : 0)); } while (n);
        std::memmove(packet.bytes.data() + used, packet.bytes.data() + 5, packet.size - 5);
        std::copy_n(h.begin(), used, packet.bytes.begin()); packet.size -= 5 - used;
        return packet;
    }
};
unsigned byte(std::byte b) { return std::to_integer<unsigned>(b); }
unsigned u16(Bytes b) { return (byte(b[0]) << 8U) | byte(b[1]); }
Packet ack(unsigned header, unsigned id) {
    Builder b; b.u16(id); return *b.finish(header);
}
Packet empty(unsigned header) { Builder b; return *b.finish(header); }
template<std::size_t N> struct Lane {
    std::array<Packet, N> items{}; std::size_t head = 0, size = 0;
    bool push(Packet p) {
        if (size == N) return false;
        items[(head + size++) % N] = std::move(p); return true;
    }
    Packet pop() { assert(size); auto p = items[head]; head = (head + 1) % N; --size; return p; }
    void clear() { head = size = 0; }
};
struct Completion {
    bool used = false, done = false, observed = false;
    expected<void, Error> result{}; std::coroutine_handle<> waiter{};
};
} // namespace detail

class CompletionOperation {
    detail::Completion* state_ = nullptr;
    expected<void, Error> immediate_{};
public:
    explicit CompletionOperation(Error e) : immediate_(unexpected(e)) {}
    explicit CompletionOperation(detail::Completion& s) : state_(&s) { s.observed = true; }
    CompletionOperation(const CompletionOperation&) = delete;
    CompletionOperation& operator=(const CompletionOperation&) = delete;
    CompletionOperation(CompletionOperation&& x) noexcept
        : state_(std::exchange(x.state_, nullptr)), immediate_(x.immediate_) {}
    ~CompletionOperation() {
        if (state_) {
            state_->waiter = {}; state_->observed = false;
            if (state_->done) state_->used = false;
        }
    }
    bool await_ready() const { return !state_ || state_->done; }
    void await_suspend(std::coroutine_handle<> h) { state_->waiter = h; }
    expected<void, Error> await_resume() const { return state_ ? state_->result : immediate_; }
};

// Platform adapter. MQTT itself depends only on this narrow nonblocking contract.
class LinuxTransport {
    net::Address endpoint_;
    std::optional<net::linux::TcpSocket> socket_;
public:
    explicit LinuxTransport(net::Address endpoint) : endpoint_(endpoint) {}
    expected<net::ConnectState, net::Error> connect() {
        close(); auto s = net::linux::TcpSocket::create();
        if (!s) return unexpected(s.error());
        socket_.emplace(std::move(*s));
        auto n = socket_->set_nonblocking(); if (!n) return unexpected(n.error());
        return socket_->connect(endpoint_);
    }
    auto finish_connect() { return socket_->finish_connect(); }
    auto read(Output b) { return socket_->read(b); }
    auto write(Bytes b) { return socket_->write(b); }
    expected<net::Ready, net::Error> poll(bool write) {
        std::array watches{net::linux::Watch::on(*socket_,
            net::Ready::readable | (write ? net::Ready::writable : net::Ready::none))};
        auto r = net::linux::wait(watches, Millis{0});
        if (!r) return unexpected(r.error());
        return watches[0].ready();
    }
    void close() { socket_.reset(); }
};

template<class Transport, class Configuration, std::size_t Capacity, class... Declarations>
class Client {
    static_assert(Capacity > 0 && Capacity < 65535);
    static_assert(decltype(Configuration::offline)::capacity <= Capacity);
    static constexpr auto declaration_count = sizeof...(Declarations);
    static consteval bool unique_manifest() {
        constexpr std::array<bool, declaration_count> kinds{Declarations::subscription...};
        constexpr std::array<std::string_view, declaration_count> names{
            []<class D>() {
                if constexpr (D::subscription) return D::filter;
                else return D::topic::pattern.view();
            }.template operator()<Declarations>()...};
        for (std::size_t i = 0; i < declaration_count; ++i)
            for (std::size_t j = i + 1; j < declaration_count; ++j)
                if (kinds[i] == kinds[j] && names[i] == names[j]) return false;
        return true;
    }
    static_assert(unique_manifest(), "Duplicate publishers or identical subscription filters are ambiguous");
    static constexpr std::size_t none = Capacity;
    enum class Phase { dormant, connecting, connack, subscribing, online };
    enum class PublishPhase { queued, puback, pubrec, pubrel, pubcomp };
    struct Pending {
        bool used = false; unsigned qos = 0; std::uint16_t id = 0;
        PublishPhase phase = PublishPhase::queued;
        detail::Packet packet; std::size_t completion = none;
        std::uint64_t sequence = 0; bool sent = false;
    };
    struct Incoming { bool used = false; std::uint16_t id = 0; detail::Packet packet; };
    Transport transport_; Configuration config_; std::tuple<Declarations...> declarations_;
    Phase phase_ = Phase::dormant; Recovery recovery_{reconnect_now{}};
    Time now_{}, retry_at_{}, handshake_deadline_{}, last_write_{}, ping_deadline_{};
    Time drain_deadline_{};
    bool draining_ = false, ping_ = false, resumed_ = false, disconnect_sent_ = false;
    std::array<Pending, Capacity> pending_{};
    std::array<Incoming, Capacity> incoming_{};
    std::array<detail::Completion, Capacity> completions_{};
    std::array<std::uint16_t, declaration_count> subscription_ids_{};
    std::array<bool, declaration_count> subscription_ready_{};
    std::array<char, 256> previous_id_{}; std::size_t previous_id_size_ = 0;
    std::uint16_t next_id_ = 0; std::uint64_t next_sequence_ = 0;
    detail::Lane<Capacity + declaration_count + 4> control_;
    detail::Packet tx_; std::size_t tx_offset_ = 0, tx_publish_ = none;
    unsigned tx_header_ = 0;
    std::array<std::byte, detail::packet_limit> rx_{}; std::size_t rx_size_ = 0;
    detail::Task task_; std::coroutine_handle<> loop_{};
    bool in_slice_ = false;

    std::uint16_t packet_id() {
        for (unsigned attempts = 0; attempts < 65535; ++attempts) {
            if (++next_id_ == 0) ++next_id_;
            bool busy = false;
            for (auto& p : pending_) busy |= p.used && p.id == next_id_;
            for (auto id : subscription_ids_) busy |= id == next_id_;
            if (!busy) return next_id_;
        }
        std::terminate(); // Capacity plus manifest is constrained below.
    }
    void complete(std::size_t index, expected<void, Error> result = {}) {
        // A resumed session may ACK an old packet while its replay is partially
        // written. Finish that copied frame, but never touch a recycled slot.
        if (tx_publish_ == index) tx_publish_ = none;
        auto completion = pending_[index].completion; pending_[index].used = false;
        if (completion != none) {
            auto& s = completions_[completion]; s.done = true; s.result = result;
            if (!s.observed) s.used = false;
        }
    }
    bool control(detail::Packet packet) {
        if (control_.push(std::move(packet))) return true;
        lost(ResourceExhausted{}); return false;
    }
    bool retry_ready() {
        return std::visit([&](auto r) {
            using R = decltype(r);
            if constexpr (std::same_as<R, stop>) return false;
            else if constexpr (std::same_as<R, reconnect_after>) return now_ >= retry_at_;
            else if constexpr (std::same_as<R, reconnect_when>) return r.ready && r.ready(r.context);
            else return true;
        }, recovery_);
    }
    void lost(DisconnectReason reason) {
        transport_.close(); phase_ = Phase::dormant; control_.clear();
        tx_.size = tx_offset_ = rx_size_ = 0; tx_publish_ = none;
        ping_ = disconnect_sent_ = false;
        subscription_ids_.fill(0); subscription_ready_.fill(false);
        // Do not replay a partially sent QoS0 packet after reconnect.
        for (std::size_t i = 0; i < Capacity; ++i)
            if (pending_[i].used && pending_[i].qos == 0 && pending_[i].sent)
                complete(i, unexpected(Error::connection_lost));
        if (draining_) { // A failed drain cannot hold shutdown indefinitely.
            for (std::size_t i = 0; i < Capacity; ++i)
                if (pending_[i].used) complete(i, unexpected(Error::connection_lost));
            draining_ = false;
        }
        recovery_ = config_.on_disconnected(reason);
        if (auto r = std::get_if<reconnect_after>(&recovery_))
            retry_at_ = now_ + std::max(r->delay, Millis{0});
    }
    void ready() {
        bool all = true;
        for (bool v : subscription_ready_) all &= v;
        if (!all) return;
        phase_ = Phase::online;
        config_.on_ready(resumed_ ? SessionState{ResumedSession{}} : SessionState{NewSession{}});
    }
    template<class W> void append_will(detail::Builder& b, W& w) {
        auto values = w.provider(); std::array<char, 512> topic{};
        auto name = W::topic::render(values.first, topic);
        std::array<std::byte, detail::packet_limit> payload{};
        auto encoded = codec<typename W::payload>::encode(values.second, payload);
        if (!name || !encoded || *encoded > payload.size()) { b.ok = false; return; }
        b.string({topic.data(), *name}); b.binary(Bytes{payload}.first(*encoded));
    }
    bool connect_packet() {
        auto identity = config_.identity(); auto auth = config_.credentials();
        if (!utf8(identity.value) || identity.value.empty() || identity.value.size() > previous_id_.size()) {
            lost(ProtocolRejected{2}); return false;
        }
        constexpr bool persistent = decltype(config_.session)::persistent;
        if constexpr (persistent) {
            if (previous_id_size_ && identity.value != std::string_view{previous_id_.data(), previous_id_size_}) {
                lost(ProtocolRejected{2}); return false;
            }
        }
        std::copy(identity.value.begin(), identity.value.end(), previous_id_.begin());
        previous_id_size_ = identity.value.size();
        detail::Builder b; b.string("MQTT"); b.byte(4);
        unsigned flags = persistent ? 0 : 2;
        using W = decltype(config_.will);
        if constexpr (!std::same_as<W, NoWill>) flags |= 4U | (W::qos << 3U) | (config_.will.retain ? 32U : 0U);
        if (auth.enabled) flags |= 0xc0U;
        b.byte(flags); b.u16(config_.keepalive_seconds); b.string(identity.value);
        if constexpr (!std::same_as<W, NoWill>) append_will(b, config_.will);
        if (auth.enabled) { b.string(auth.username); b.binary(auth.password); }
        auto p = b.finish(0x10);
        if (!p) { lost(ResourceExhausted{}); return false; }
        phase_ = Phase::connack;
        return control(*p);
    }
    void begin_connect() {
        auto r = transport_.connect();
        if (!r) { lost(TransportError{r.error()}); return; }
        handshake_deadline_ = now_ + config_.handshake_timeout;
        last_write_ = now_;
        phase_ = Phase::connecting;
        if (*r == net::ConnectState::connected) (void)connect_packet();
    }
    void establish(bool resumed) {
        resumed_ = resumed;
        if (!resumed) {
            for (auto& in : incoming_) in.used = false;
            for (std::size_t i = 0; i < Capacity; ++i) {
                auto& p = pending_[i];
                if (!p.used) continue;
                if (p.phase == PublishPhase::pubcomp || p.phase == PublishPhase::pubrel)
                    complete(i, unexpected(Error::session_lost));
            }
        }
        for (auto& p : pending_) {
            if (!p.used) continue;
            if (p.phase == PublishPhase::pubcomp || p.phase == PublishPhase::pubrel)
                p.phase = PublishPhase::pubrel;
            else {
                if (p.qos && p.sent) p.packet.bytes[0] |= std::byte{8};
                p.phase = PublishPhase::queued;
            }
        }
        phase_ = Phase::subscribing;
        handshake_deadline_ = now_ + config_.handshake_timeout;
        std::size_t index = 0;
        std::apply([&](auto&... decl) { ([&] {
            using D = std::remove_cvref_t<decltype(decl)>;
            if constexpr (D::subscription) {
                auto id = packet_id(); subscription_ids_[index] = id;
                detail::Builder b; b.u16(id); b.string(D::filter); b.byte(D::qos);
                auto p = b.finish(0x82);
                if (!p) lost(ResourceExhausted{});
                else if (phase_ != Phase::dormant) (void)control(*p);
            } else subscription_ready_[index] = true;
            ++index;
        }(), ...); }, declarations_);
        if (phase_ != Phase::dormant) ready();
    }
    void dispatch(std::string_view topic, Bytes payload) {
        std::apply([&](auto&... decl) { ([&] {
            using D = std::remove_cvref_t<decltype(decl)>;
            if constexpr (D::subscription) {
                if (!matches(D::filter, topic)) return;
                auto value = codec<typename D::payload>::decode(payload);
                if (value) decl.handler(*value);
            }
        }(), ...); }, declarations_);
    }
    bool inbound_publish(unsigned header, Bytes b) {
        unsigned qos = (header >> 1U) & 3U;
        if (qos == 3 || (!qos && (header & 8U)) || b.size() < 2) return false;
        auto n = detail::u16(b); b = b.subspan(2);
        if (n > b.size()) return false;
        std::string_view name{reinterpret_cast<const char*>(b.data()), n};
        if (!topic_name(name)) return false;
        b = b.subspan(n); unsigned id = 0;
        if (qos) { if (b.size() < 2 || !(id = detail::u16(b))) return false; b = b.subspan(2); }
        if (qos == 2) {
            for (auto& in : incoming_) if (in.used && in.id == id)
                return control(detail::ack(0x50, id));
            for (auto& in : incoming_) if (!in.used) {
                in.used = true; in.id = static_cast<std::uint16_t>(id);
                detail::Builder saved; saved.string(name); saved.data(b);
                auto p = saved.finish(0x30);
                if (!p) { lost(ResourceExhausted{}); return true; }
                in.packet = *p; return control(detail::ack(0x50, id));
            }
            lost(ResourceExhausted{}); return true;
        }
        if (qos && !control(detail::ack(0x40, id))) return true;
        dispatch(name, b); return true;
    }
    void received(unsigned header, Bytes b) {
        if (phase_ == Phase::connack) {
            if (header != 0x20 || b.size() != 2 || detail::byte(b[0]) > 1 || detail::byte(b[1]) > 5 ||
                (detail::byte(b[1]) && detail::byte(b[0])) ||
                (!decltype(config_.session)::persistent && detail::byte(b[0]))) {
                lost(MalformedPacket{}); return;
            }
            auto code = detail::byte(b[1]);
            if (code) {
                if (code >= 4) lost(AuthenticationFailed{static_cast<std::uint8_t>(code)});
                else lost(ProtocolRejected{static_cast<std::uint8_t>(code)});
            } else establish(detail::byte(b[0]) != 0);
            return;
        }
        if (phase_ != Phase::subscribing && phase_ != Phase::online) { lost(MalformedPacket{}); return; }
        if ((header & 0xf0U) == 0x30U) {
            if (!inbound_publish(header, b)) lost(MalformedPacket{});
            return;
        }
        if (header == 0xd0 && b.empty() && ping_) { ping_ = false; return; }
        if (header == 0x90 && b.size() == 3) {
            auto id = detail::u16(b); bool found = false; std::size_t index = 0;
            std::apply([&](auto&... decl) { ([&] {
                using D = std::remove_cvref_t<decltype(decl)>;
                if constexpr (D::subscription) {
                    if (id && subscription_ids_[index] == id) {
                        found = true; auto granted = detail::byte(b[2]);
                        if (granted > 2 && granted != 128) lost(MalformedPacket{});
                        else if (granted != D::qos) lost(SubscriptionRejected{index, static_cast<std::uint8_t>(granted)});
                        else { subscription_ready_[index] = true; subscription_ids_[index] = 0; }
                    }
                }
                ++index;
            }(), ...); }, declarations_);
            if (!found) lost(MalformedPacket{});
            else if (phase_ == Phase::subscribing) ready();
            return;
        }
        if (b.size() != 2 || !detail::u16(b)) { lost(MalformedPacket{}); return; }
        auto id = detail::u16(b);
        if (header == 0x62) { // Unknown/duplicate PUBREL is always answered, never redelivered.
            for (auto& in : incoming_) if (in.used && in.id == id) {
                auto packet = in.packet; in.used = false;
                std::size_t offset = 1; while (detail::byte(packet.bytes[offset++]) & 128U) {}
                auto body = Bytes{packet.bytes}.subspan(offset, packet.size - offset);
                auto length = detail::u16(body); body = body.subspan(2);
                auto name = std::string_view{reinterpret_cast<const char*>(body.data()), length};
                if (!control(detail::ack(0x70, id))) return;
                dispatch(name, body.subspan(length)); return;
            }
            (void)control(detail::ack(0x70, id)); return;
        }
        for (std::size_t i = 0; i < Capacity; ++i) {
            auto& p = pending_[i]; if (!p.used || p.id != id) continue;
            if (header == 0x40 && p.qos == 1 && p.sent &&
                (p.phase == PublishPhase::puback || p.phase == PublishPhase::queued)) { complete(i); return; }
            if (header == 0x50 && p.qos == 2 && p.sent && (p.phase == PublishPhase::queued ||
                p.phase == PublishPhase::pubrec || p.phase == PublishPhase::pubcomp || p.phase == PublishPhase::pubrel)) {
                p.phase = PublishPhase::pubrel; return;
            }
            if (header == 0x70 && p.qos == 2 && (p.phase == PublishPhase::pubcomp ||
                (resumed_ && p.phase == PublishPhase::pubrel))) { complete(i); return; }
            lost(MalformedPacket{}); return;
        }
        // MQTT acknowledgements for completed IDs can be duplicates. Unknown types cannot.
        if (header != 0x40 && header != 0x50 && header != 0x70) lost(MalformedPacket{});
    }
    bool parse_frames() {
        while (rx_size_ >= 2) {
            std::size_t remaining = 0, multiplier = 1, offset = 1;
            for (;;) {
                if (offset >= rx_size_) return true;
                unsigned digit = detail::byte(rx_[offset++]);
                remaining += (digit & 127U) * multiplier;
                if (!(digit & 128U)) break;
                if (offset == 5) { lost(MalformedPacket{}); return false; }
                multiplier *= 128;
            }
            if (remaining > rx_.size() - offset) { lost(ResourceExhausted{}); return false; }
            if (rx_size_ < offset + remaining) return true;
            received(detail::byte(rx_[0]), Bytes{rx_}.subspan(offset, remaining));
            if (phase_ == Phase::dormant) return false;
            rx_size_ -= offset + remaining;
            std::memmove(rx_.data(), rx_.data() + offset + remaining, rx_size_);
        }
        return true;
    }
    void read_slice() {
        for (unsigned budget = 0; budget < 4; ++budget) {
            auto r = transport_.read(Output{rx_}.subspan(rx_size_));
            if (!r) {
                if (r.error() != net::Error::would_block && r.error() != net::Error::interrupted)
                    lost(TransportError{r.error()});
                return;
            }
            if (r->closed) { lost(RemoteClosed{}); return; }
            if (!r->size) return;
            rx_size_ += r->size; if (!parse_frames()) return;
        }
    }
    bool select_tx() {
        if (tx_.size) return true;
        tx_publish_ = none;
        if (control_.size) tx_ = control_.pop();
        else if (phase_ == Phase::online) {
            std::size_t chosen = none;
            for (std::size_t i = 0; i < Capacity; ++i) {
                auto& p = pending_[i];
                if (p.used && (p.phase == PublishPhase::queued || p.phase == PublishPhase::pubrel) &&
                    (chosen == none || p.sequence < pending_[chosen].sequence)) chosen = i;
            }
            if (chosen != none) {
                auto& p = pending_[chosen]; tx_publish_ = chosen;
                tx_ = p.phase == PublishPhase::pubrel ? detail::ack(0x62, p.id) : p.packet;
                p.sent = true;
            }
        }
        tx_offset_ = 0;
        tx_header_ = tx_.size ? detail::byte(tx_.bytes[0]) : 0;
        return tx_.size != 0;
    }
    void write_slice() {
        for (unsigned budget = 0; budget < 4 && select_tx(); ++budget) {
            auto r = transport_.write(Bytes{tx_.bytes}.subspan(tx_offset_, tx_.size - tx_offset_));
            if (!r) {
                if (r.error() != net::Error::would_block && r.error() != net::Error::interrupted)
                    lost(TransportError{r.error()});
                return;
            }
            if (!*r) { lost(RemoteClosed{}); return; }
            tx_offset_ += *r;
            if (tx_offset_ != tx_.size) continue;
            last_write_ = now_; tx_.size = tx_offset_ = 0;
            if (tx_publish_ != none) {
                auto i = std::exchange(tx_publish_, none); auto& p = pending_[i];
                if (!p.qos) complete(i);
                else if (tx_header_ == 0x62) p.phase = PublishPhase::pubcomp;
                else if (p.phase != PublishPhase::pubrel)
                    p.phase = p.qos == 1 ? PublishPhase::puback : PublishPhase::pubrec;
            }
            if (tx_header_ == 0xc0) { ping_ = true; ping_deadline_ = now_ + std::chrono::seconds{config_.keepalive_seconds}; }
            if (tx_header_ == 0xe0) { lost(GracefulDisconnect{}); return; }
        }
    }
    void step() {
        if (draining_ && now_ >= drain_deadline_) {
            auto action = config_.on_disconnect_timeout();
            if (auto extension = std::get_if<extend_drain>(&action); extension && extension->duration > Millis{0})
                drain_deadline_ = now_ + extension->duration;
            else { lost(DisconnectTimeout{}); return; }
        }
        if (phase_ == Phase::dormant) {
            if (retry_ready()) begin_connect();
            return;
        }
        if (phase_ != Phase::online && now_ >= handshake_deadline_) { lost(HandshakeTimeout{}); return; }
        if (ping_ && now_ >= ping_deadline_) { lost(KeepAliveTimeout{}); return; }
        auto r = transport_.poll(phase_ == Phase::connecting || tx_.size || control_.size);
        if (!r) { lost(TransportError{r.error()}); return; }
        if (phase_ == Phase::connecting) {
            if (!net::any(*r & (net::Ready::writable | net::Ready::error | net::Ready::hangup))) return;
            auto result = transport_.finish_connect();
            if (!result) { lost(TransportError{result.error()}); return; }
            if (!connect_packet()) return;
        }
        // Read readiness before hangup so bytes preceding FIN are consumed.
        if (net::any(*r & net::Ready::readable)) read_slice();
        if (phase_ == Phase::dormant) return;
        if (net::any(*r & (net::Ready::error | net::Ready::hangup))) { lost(RemoteClosed{}); return; }
        if (phase_ == Phase::online && !ping_ && config_.keepalive_seconds &&
            now_ - last_write_ >= std::chrono::seconds{config_.keepalive_seconds}) {
            bool already_queued = tx_header_ == 0xc0 && tx_.size;
            for (std::size_t i = 0; i < control_.size; ++i)
                already_queued |= control_.items[(control_.head + i) % control_.items.size()].bytes[0] == std::byte{0xc0};
            if (!already_queued && !control(detail::empty(0xc0))) return;
        }
        write_slice();
        if (phase_ != Phase::online || !draining_ || disconnect_sent_) return;
        bool pending = false; for (auto& p : pending_) pending |= p.used;
        bool inbound = false; for (auto& p : incoming_) inbound |= p.used;
        if (!pending && !inbound && !control_.size && !tx_.size && !ping_) {
            disconnect_sent_ = true; (void)control(detail::empty(0xe0));
        }
    }
    detail::Task service() {
        for (;;) { co_await std::suspend_always{}; step(); }
    }
    template<class Declaration> expected<std::size_t, Error> enqueue(unsigned qos,
        const typename Declaration::topic::component_tuple& components,
        const typename Declaration::payload& value, bool retain, std::size_t completion = none) {
        if (draining_) return unexpected(Error::draining);
        std::size_t count = 0, index = none;
        for (std::size_t i = 0; i < Capacity; ++i) {
            if (pending_[i].used) ++count; else if (index == none) index = i;
        }
        if (phase_ != Phase::online) {
            if constexpr (decltype(config_.offline)::capacity == 0) return unexpected(Error::offline);
            else if (count >= decltype(config_.offline)::capacity) return unexpected(Error::full);
        }
        if (index == none) return unexpected(Error::full);
        std::array<char, 512> topic{};
        auto name = Declaration::topic::render(components, topic);
        if (!name) return unexpected(name.error());
        std::array<std::byte, detail::packet_limit> payload{};
        auto encoded = codec<typename Declaration::payload>::encode(value, payload);
        if (!encoded) return unexpected(encoded.error());
        if (*encoded > payload.size()) return unexpected(Error::too_large);
        auto id = qos ? packet_id() : 0;
        detail::Builder b; b.string({topic.data(), *name}); if (qos) b.u16(id);
        b.data(Bytes{payload}.first(*encoded)); auto p = b.finish(0x30 | (qos << 1U) | (retain ? 1U : 0U));
        if (!p) return unexpected(p.error());
        pending_[index] = Pending{true, qos, static_cast<std::uint16_t>(id),
            PublishPhase::queued, *p, completion, next_sequence_++, false};
        return index;
    }
    template<class TopicType, std::size_t I = 0> static consteval std::size_t publisher_index() {
        if constexpr (I == declaration_count) return I;
        else {
            using D = std::tuple_element_t<I, std::tuple<Declarations...>>;
            if constexpr (!D::subscription && std::same_as<typename D::topic, TopicType>) return I;
            else return publisher_index<TopicType, I + 1>();
        }
    }
public:
    Client(Transport transport, Configuration config, Declarations... declarations)
        : transport_(std::move(transport)), config_(std::move(config)), declarations_(std::move(declarations)...) {
        static_assert(Capacity + declaration_count < 65535);
        static_assert(((Declarations::topic::pattern.size() < 512) && ...));
        using W = decltype(config_.will);
        if constexpr (!std::same_as<W, NoWill>) {
            constexpr auto index = publisher_index<typename W::topic>();
            static_assert(index < declaration_count, "Will must refer to a declared publisher");
            if constexpr (index < declaration_count) {
                using D = std::tuple_element_t<index, std::tuple<Declarations...>>;
                static_assert(std::same_as<typename D::payload, typename W::payload>,
                    "Will uses the declared publisher's application type and codec");
            }
        }
    }
    Client(const Client&) = delete; Client& operator=(const Client&) = delete;
    ~Client() { if (loop_) loop_.destroy(); task_.reset(); transport_.close(); }
    class Runner {
        Client* client_;
    public:
        explicit Runner(Client* c) : client_(c) {}
        explicit operator bool() const { return client_ && client_->loop_; }
        // Cooperative scheduler calls once per tick. All I/O is nonblocking.
        void resume(Time now = std::chrono::steady_clock::now()) {
            if (!*this) return;
            assert(!client_->in_slice_); client_->in_slice_ = true;
            client_->now_ = now; client_->loop_.resume();
            // Resume observers after wire state has settled for this slice.
            for (auto& s : client_->completions_)
                if (s.used && s.done && s.waiter) std::exchange(s.waiter, {}).resume();
            client_->in_slice_ = false;
        }
    };
    Runner run() {
        if (!loop_) {
            task_ = service();
            if (task_) { loop_ = task_.release(); }
        }
        if (phase_ == Phase::dormant && std::holds_alternative<stop>(recovery_))
            recovery_ = reconnect_now{};
        return Runner{this};
    }
    void disconnect(Millis timeout) {
        if (!draining_) { draining_ = true; drain_deadline_ = now_ + std::max(timeout, Millis{0}); }
    }
    template<class D> class PublisherView {
        Client* client_;
    public:
        explicit PublisherView(Client* c) : client_(c) {}
        using Components = typename D::topic::component_tuple;
        using Payload = typename D::payload;
        expected<void, Error> publish_qos0(const Components& c, const Payload& value, bool retain = false) {
            auto r = client_->template enqueue<D>(0, c, value, retain);
            if (!r) return unexpected(r.error());
            return {};
        }
        expected<void, Error> publish_qos1(const Components& c, const Payload& value, bool retain = false) {
            auto r = client_->template enqueue<D>(1, c, value, retain);
            if (!r) return unexpected(r.error());
            return {};
        }
        CompletionOperation publish_qos2(const Components& c, const Payload& value, bool retain = false) {
            for (std::size_t i = 0; i < Capacity; ++i) {
                auto& s = client_->completions_[i]; if (s.used) continue;
                auto r = client_->template enqueue<D>(2, c, value, retain, i);
                if (!r) return CompletionOperation{r.error()};
                s = detail::Completion{true, false, false, {}, {}};
                return CompletionOperation{s};
            }
            return CompletionOperation{Error::full};
        }
    };
    template<class TopicType> auto publisher_view() {
        constexpr auto index = publisher_index<TopicType>();
        static_assert(index < declaration_count, "Publisher must be in client manifest");
        using D = std::tuple_element_t<index, std::tuple<Declarations...>>;
        return PublisherView<D>{this};
    }
};

template<std::size_t Capacity, class Transport, class Configuration, class... D>
auto client(Transport transport, Configuration config, D... declarations) {
    return Client<Transport, Configuration, Capacity, D...>{std::move(transport),
        std::move(config), std::move(declarations)...};
}
} // namespace apsl::mqtt

namespace example {
struct DeviceId { std::string_view value; };
struct State { unsigned value; };
} // namespace example
template<> struct apsl::mqtt::topic_component<example::DeviceId> {
    static constexpr std::size_t max_size = 32;
    static std::string_view view(const example::DeviceId& id) { return id.value; }
};
template<> struct apsl::mqtt::codec<example::State> {
    static expected<std::size_t, Error> encode(const example::State& v, Output out) {
        if (v.value > 100) return unexpected(Error::invalid_value);
        if (out.empty()) return unexpected(Error::too_large);
        out[0] = static_cast<std::byte>(v.value); return std::size_t{1};
    }
    static expected<example::State, Error> decode(Bytes in) {
        if (in.size() != 1 || detail::byte(in[0]) > 100) return unexpected(Error::invalid_value);
        return example::State{detail::byte(in[0])};
    }
};
namespace example {
using StateTopic = apsl::mqtt::Topic<"bison/{device}/state", DeviceId>;
using CommandTopic = apsl::mqtt::Topic<"bison/+/command">;
}

namespace tests {
using namespace apsl::mqtt;
using example::State;
using example::StateTopic;
using example::CommandTopic;
// Scripted transport deliberately splits every frame/write; no external broker,
// sleeps or allocator is needed. The broker-side packet checks below inspect
// wire bytes independently from Client's parsing/state transitions.
struct Wire {
    std::array<std::byte, 32768> input{}, output{};
    std::size_t in_size = 0, in_cursor = 0, out_size = 0;
    std::size_t read_chunk = 1, write_chunk = 1;
    bool blocked = false, closed = false, connect_blocked = false;
    unsigned connects = 0;
    void feed(Bytes bytes) {
        if (in_cursor == in_size) in_size = in_cursor = 0;
        assert(bytes.size() <= input.size() - in_size);
        std::copy(bytes.begin(), bytes.end(), input.begin() + static_cast<std::ptrdiff_t>(in_size));
        in_size += bytes.size();
    }
    void feed(std::initializer_list<unsigned> values) {
        std::array<std::byte, 4096> bytes{}; std::size_t n = 0;
        for (auto v : values) bytes[n++] = static_cast<std::byte>(v);
        feed(Bytes{bytes}.first(n));
    }
    void clear_output() { out_size = 0; }
    Bytes bytes() const { return Bytes{output}.first(out_size); }
};
struct FakeTransport {
    Wire* wire;
    expected<apsl::net::ConnectState, apsl::net::Error> connect() {
        ++wire->connects; wire->closed = false;
        return wire->connect_blocked ? apsl::net::ConnectState::in_progress : apsl::net::ConnectState::connected;
    }
    expected<void, apsl::net::Error> finish_connect() { return {}; }
    expected<apsl::net::ReadResult, apsl::net::Error> read(Output out) {
        if (wire->closed) return apsl::net::ReadResult{0, true};
        auto n = std::min({out.size(), wire->read_chunk, wire->in_size - wire->in_cursor});
        if (!n) return unexpected(apsl::net::Error::would_block);
        std::copy_n(wire->input.begin() + static_cast<std::ptrdiff_t>(wire->in_cursor), n, out.begin());
        wire->in_cursor += n; return apsl::net::ReadResult{n, false};
    }
    expected<std::size_t, apsl::net::Error> write(Bytes bytes) {
        if (wire->blocked) return unexpected(apsl::net::Error::would_block);
        auto n = std::min(wire->write_chunk, bytes.size());
        assert(wire->out_size + n <= wire->output.size());
        std::copy_n(bytes.begin(), n, wire->output.begin() + static_cast<std::ptrdiff_t>(wire->out_size));
        wire->out_size += n; return n;
    }
    expected<apsl::net::Ready, apsl::net::Error> poll(bool write) {
        auto r = apsl::net::Ready::none;
        if (wire->in_cursor != wire->in_size || wire->closed) r |= apsl::net::Ready::readable;
        if (write && !wire->blocked && !wire->connect_blocked) r |= apsl::net::Ready::writable;
        return r;
    }
    void close() { wire->closed = true; }
};
Time clock() { return Time{} + Millis{10000}; }
template<class Runner> void ticks(Runner& runner, unsigned n = 32, Time now = clock()) {
    while (n--) runner.resume(now);
}
template<class Ready, class Disconnected, class Session = ephemeral_session,
         class Offline = buffer_offline<4>, class WillType = NoWill>
auto config(Ready ready, Disconnected disconnected, Session session = {}, Offline offline = {}, WillType will = {}) {
    return Config{[] { return Identity{"bison-test"}; }, [] { return Credentials{}; },
        std::move(ready), std::move(disconnected), []() -> DrainAction { return close_transport{}; },
        offline, session, std::move(will), std::uint16_t{2}, Millis{1000}};
}
struct Frame { unsigned header; Bytes body; };
template<class F> void packets(Bytes wire, F f) {
    std::size_t cursor = 0;
    while (cursor < wire.size()) {
        auto header = detail::byte(wire[cursor++]); std::size_t len = 0, multiplier = 1;
        unsigned digit;
        do { assert(cursor < wire.size()); digit = detail::byte(wire[cursor++]);
             len += (digit & 127U) * multiplier; multiplier *= 128; } while (digit & 128U);
        assert(len <= wire.size() - cursor); f(Frame{header, wire.subspan(cursor, len)}); cursor += len;
    }
}
unsigned publish_id(Bytes wire, unsigned qos) {
    unsigned id = 0;
    packets(wire, [&](Frame f) {
        if ((f.header & 0xf0U) != 0x30 || ((f.header >> 1U) & 3U) != qos) return;
        auto n = detail::u16(f.body); assert(n + 4 <= f.body.size());
        id = detail::u16(f.body.subspan(n + 2));
    });
    assert(id); return id;
}
bool contains(Bytes wire, unsigned header, unsigned id = 0) {
    bool found = false;
    packets(wire, [&](Frame f) { if (f.header == header &&
        (!id || (f.body.size() >= 2 && detail::u16(f.body) == id))) found = true; });
    return found;
}
void feed_ack(Wire& wire, unsigned header, unsigned id) { wire.feed({header, 2, id >> 8U, id & 255U}); }
template<class Runner> void connect(Wire& wire, Runner& runner, bool resumed = false) {
    ticks(runner); assert(contains(wire.bytes(), 0x10));
    wire.clear_output(); wire.feed({0x20, 2, resumed ? 1U : 0U, 0}); ticks(runner);
}
detail::Task observe(CompletionOperation op, unsigned& calls, expected<void, Error>& result) {
    result = co_await op; ++calls;
}

void basic_and_shutdown() {
    Wire wire; unsigned ready = 0, disconnected = 0, callbacks = 0;
    auto cfg = config([&](SessionState s) { assert(std::holds_alternative<NewSession>(s)); ++ready; },
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<GracefulDisconnect>(r)); ++disconnected; return stop{}; });
    auto c = client<4>(FakeTransport{&wire}, cfg, publish<StateTopic, State>(),
        subscribe<CommandTopic, State, 2>([&](const State& state) { assert(state.value == 42); ++callbacks; }));
    auto p = c.publisher_view<StateTopic>();
    assert(p.publish_qos0({example::DeviceId{"one"}}, State{5}, true));
    auto runner = c.run(); assert(runner); connect(wire, runner);
    assert(!ready); unsigned sid = 0;
    packets(wire.bytes(), [&](Frame f) { if (f.header == 0x82) { sid = detail::u16(f.body); assert(detail::byte(f.body.back()) == 2); } });
    assert(sid); wire.clear_output(); wire.feed({0x90, 3, sid >> 8U, sid & 255U, 2}); ticks(runner);
    assert(ready == 1); assert(contains(wire.bytes(), 0x31)); wire.clear_output();
    assert(!p.publish_qos0({example::DeviceId{"bad/slash"}}, State{1}));
    assert(!p.publish_qos0({example::DeviceId{"one"}}, State{101}));
    assert(p.publish_qos1({example::DeviceId{"one"}}, State{7}));
    unsigned completed = 0; expected<void, Error> result;
    auto waiter = observe(p.publish_qos2({example::DeviceId{"one"}}, State{9}), completed, result);
    assert(waiter && !waiter.done()); ticks(runner);
    auto q1 = publish_id(wire.bytes(), 1), q2 = publish_id(wire.bytes(), 2); assert(q1 != q2);
    assert(!completed); wire.clear_output();
    c.disconnect(Millis{1000});
    auto rejected = p.publish_qos1({example::DeviceId{"one"}}, State{8});
    assert(!rejected && rejected.error() == Error::draining);
    feed_ack(wire, 0x50, q2); feed_ack(wire, 0x40, q1); ticks(runner);
    assert(contains(wire.bytes(), 0x62, q2)); assert(!contains(wire.bytes(), 0xe0));
    assert(!completed); wire.clear_output();
    feed_ack(wire, 0x50, q2); ticks(runner); assert(contains(wire.bytes(), 0x62, q2));
    wire.clear_output(); feed_ack(wire, 0x70, q2); ticks(runner);
    assert(completed == 1 && result && waiter.done());
    assert(contains(wire.bytes(), 0xe0) && disconnected == 1);
    // Explicitly drive again after a stopped graceful disconnect.
    runner = c.run(); wire.clear_output(); connect(wire, runner); assert(ready == 1);
    packets(wire.bytes(), [&](Frame f) { if (f.header == 0x82) sid = detail::u16(f.body); });
    wire.clear_output(); wire.feed({0x90, 3, sid >> 8U, sid & 255U, 2}); ticks(runner); assert(ready == 2);
    assert(!callbacks);
}

void inbound_and_validation() {
    Wire wire; wire.read_chunk = 4096; wire.write_chunk = 4096;
    unsigned ready = 0, calls = 0, failures = 0;
    auto c = client<4>(FakeTransport{&wire}, config([&](SessionState) { ++ready; },
        [&](const DisconnectReason& reason) -> Recovery { assert(std::holds_alternative<MalformedPacket>(reason)); ++failures; return stop{}; }),
        subscribe<CommandTopic, State, 2>([&](const State& s) { assert(s.value == 42); ++calls; }));
    auto runner = c.run(); connect(wire, runner); unsigned sid = 0;
    packets(wire.bytes(), [&](Frame f) { if (f.header == 0x82) sid = detail::u16(f.body); });
    wire.feed({0x90, 3, sid >> 8U, sid & 255U, 2}); ticks(runner); assert(ready == 1); wire.clear_output();
    auto feed = [&](unsigned header, unsigned id, unsigned value) {
        detail::Builder b; b.string("bison/one/command"); if ((header >> 1U) & 3U) b.u16(id); b.byte(value);
        auto packet = *b.finish(header); wire.feed(Bytes{packet.bytes}.first(packet.size));
    };
    feed(0x34, 7, 42); feed(0x3c, 7, 42); ticks(runner);
    assert(calls == 0 && contains(wire.bytes(), 0x50, 7)); wire.clear_output();
    feed_ack(wire, 0x62, 7); feed_ack(wire, 0x62, 7); ticks(runner);
    assert(calls == 1 && contains(wire.bytes(), 0x70, 7)); wire.clear_output();
    feed(0x32, 8, 255); ticks(runner); assert(calls == 1 && contains(wire.bytes(), 0x40, 8));
    feed(0x30, 0, 42); ticks(runner); assert(calls == 2);
    feed(0x36, 9, 42); ticks(runner); assert(failures == 1);
    assert(matches("bison/+/command", "bison//command"));
    assert(matches("bison/#", "bison")); assert(!matches("#", "$SYS/state"));
    assert(matches("$SYS/#", "$SYS/state")); assert(!filter_name("bison/a+"));
    assert(!topic_name(std::string_view{"a\0b", 3})); assert(!utf8("\xc0\x80"));
}

void bounds_and_cancel() {
    Wire wire; unsigned ready = 0;
    auto c = client<4>(FakeTransport{&wire}, config([&](SessionState) { ++ready; },
        [](const DisconnectReason&) -> Recovery { return stop{}; }), publish<StateTopic, State>());
    auto p = c.publisher_view<StateTopic>();
    for (unsigned i = 0; i < 4; ++i) assert(p.publish_qos1({example::DeviceId{"x"}}, State{i}));
    auto full = p.publish_qos1({example::DeviceId{"x"}}, State{0}); assert(!full && full.error() == Error::full);
    auto runner = c.run(); connect(wire, runner); assert(ready == 1);
    std::array<unsigned, 4> ids{}; std::size_t used = 0;
    packets(wire.bytes(), [&](Frame f) { if (f.header == 0x32) ids[used++] = detail::u16(f.body.subspan(detail::u16(f.body) + 2)); });
    assert(used == 4); wire.clear_output();
    for (auto id : ids) feed_ack(wire, 0x40, id);
    ticks(runner);
    unsigned completed = 0; expected<void, Error> result;
    auto observer = observe(p.publish_qos2({example::DeviceId{"x"}}, State{1}), completed, result);
    ticks(runner); auto q2 = publish_id(wire.bytes(), 2); wire.clear_output();
    observer.reset(); // Detach destroyed coroutine; protocol transaction continues.
    feed_ack(wire, 0x50, q2); ticks(runner); assert(contains(wire.bytes(), 0x62, q2));
    feed_ack(wire, 0x70, q2); ticks(runner); assert(!completed);
    auto operation = p.publish_qos2({example::DeviceId{"x"}}, State{1}); assert(!operation.await_ready());
    Wire offline;
    auto fail = client<4>(FakeTransport{&offline}, config([](SessionState) {},
        [](const DisconnectReason&) -> Recovery { return stop{}; }, ephemeral_session{}, fail_immediately{}), publish<StateTopic, State>());
    auto fail_pub = fail.publisher_view<StateTopic>();
    auto rejected = fail_pub.publish_qos0({example::DeviceId{"x"}}, State{1});
    assert(!rejected && rejected.error() == Error::offline);
}

void persistent_reconnect() {
    Wire wire; wire.read_chunk = wire.write_chunk = 4096;
    unsigned ready = 0, resumed = 0, disconnected = 0;
    auto cfg = config([&](SessionState s) { ++ready; resumed += std::holds_alternative<ResumedSession>(s); },
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<RemoteClosed>(r)); ++disconnected; return reconnect_after{Millis{10}}; }, persistent_session{});
    auto c = client<4>(FakeTransport{&wire}, cfg, publish<StateTopic, State>());
    auto runner = c.run(); connect(wire, runner); assert(ready == 1); wire.clear_output();
    unsigned completed = 0; expected<void, Error> result;
    auto waiter = observe(c.publisher_view<StateTopic>().publish_qos2({example::DeviceId{"x"}}, State{2}), completed, result);
    ticks(runner); auto id = publish_id(wire.bytes(), 2); wire.clear_output();
    feed_ack(wire, 0x50, id); ticks(runner); assert(contains(wire.bytes(), 0x62, id));
    wire.clear_output(); wire.closed = true; ticks(runner); assert(disconnected == 1 && wire.connects == 1);
    ticks(runner, 32, clock() + Millis{10}); assert(wire.connects == 2 && contains(wire.bytes(), 0x10));
    wire.clear_output(); wire.feed({0x20, 2, 1, 0}); ticks(runner, 32, clock() + Millis{10});
    assert(ready == 2 && resumed == 1 && contains(wire.bytes(), 0x62, id));
    wire.clear_output(); feed_ack(wire, 0x70, id); ticks(runner); assert(completed == 1 && result);
    // A lost session cannot silently turn an already released QoS2 publish into a new one.
    waiter.reset(); completed = 0;
    auto lost_session = observe(c.publisher_view<StateTopic>().publish_qos2({example::DeviceId{"x"}}, State{3}), completed, result);
    ticks(runner); id = publish_id(wire.bytes(), 2); wire.clear_output();
    feed_ack(wire, 0x50, id); ticks(runner); wire.clear_output(); wire.closed = true; ticks(runner);
    ticks(runner, 32, clock() + Millis{10}); wire.clear_output(); wire.feed({0x20, 2, 0, 0}); ticks(runner, 32, clock() + Millis{10});
    assert(completed == 1 && !result && result.error() == Error::session_lost);
    assert(!contains(wire.bytes(), 0x34) && lost_session.done());
}

void timers_and_rejection() {
    Wire wire; wire.read_chunk = wire.write_chunk = 4096;
    unsigned timeouts = 0;
    auto c = client<4>(FakeTransport{&wire}, config([](SessionState) {},
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<KeepAliveTimeout>(r)); ++timeouts; return stop{}; }), publish<StateTopic, State>());
    auto runner = c.run(); connect(wire, runner); wire.clear_output();
    ticks(runner, 1, clock() + Millis{2000}); assert(contains(wire.bytes(), 0xc0));
    wire.feed({0xd0, 0}); ticks(runner, 1, clock() + Millis{2001});
    assert(!timeouts); wire.clear_output(); ticks(runner, 1, clock() + Millis{4000});
    assert(contains(wire.bytes(), 0xc0)); ticks(runner, 1, clock() + Millis{6000}); assert(timeouts == 1);
    Wire rejected; unsigned rejection = 0;
    auto s = client<4>(FakeTransport{&rejected}, config([](SessionState) { assert(false); },
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<SubscriptionRejected>(r)); ++rejection; return stop{}; }),
        subscribe<CommandTopic, State, 2>([](const State&) {}));
    auto subrunner = s.run(); connect(rejected, subrunner); unsigned id = 0;
    packets(rejected.bytes(), [&](Frame f) { if (f.header == 0x82) id = detail::u16(f.body); });
    rejected.feed({0x90, 3, id >> 8U, id & 255U, 1}); ticks(subrunner); assert(rejection == 1);
    Wire drain; drain.write_chunk = drain.read_chunk = 4096; unsigned drain_timeout = 0;
    auto d = client<4>(FakeTransport{&drain}, config([](SessionState) {},
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<DisconnectTimeout>(r)); ++drain_timeout; return stop{}; }), publish<StateTopic, State>());
    auto drunner = d.run(); connect(drain, drunner); unsigned completed = 0; expected<void, Error> result;
    auto waiter = observe(d.publisher_view<StateTopic>().publish_qos2({example::DeviceId{"x"}}, State{1}), completed, result);
    drain.blocked = true; d.disconnect(Millis{10}); ticks(drunner, 1, clock() + Millis{10});
    assert(drain_timeout == 1 && completed == 1 && !result && waiter.done());
    Wire handshake; handshake.connect_blocked = true; unsigned handshake_timeout = 0;
    auto h = client<4>(FakeTransport{&handshake}, config([](SessionState) { assert(false); },
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<HandshakeTimeout>(r)); ++handshake_timeout; return stop{}; }));
    auto hr = h.run(); ticks(hr, 1); ticks(hr, 1, clock() + Millis{1000}); assert(handshake_timeout == 1);
}

void credentials_and_will() {
    Wire wire; wire.write_chunk = 4096; unsigned identity_calls = 0, auth_calls = 0, will_calls = 0;
    std::array password{std::byte{0}, std::byte{0xff}};
    auto cfg = Config{[&] { ++identity_calls; return Identity{"bison-id"}; },
        [&] { ++auth_calls; return Credentials{"user", password, true}; }, [](SessionState) {},
        [](const DisconnectReason&) -> Recovery { return reconnect_now{}; },
        []() -> DrainAction { return close_transport{}; }, buffer_offline<4>{}, ephemeral_session{},
        will<StateTopic, State, 1>([&] { ++will_calls; return std::pair{StateTopic::component_tuple{example::DeviceId{"one"}}, State{0}}; }, true)};
    auto c = client<4>(FakeTransport{&wire}, cfg, publish<StateTopic, State>());
    auto runner = c.run(); ticks(runner);
    packets(wire.bytes(), [&](Frame f) { assert(f.header == 0x10); assert(detail::byte(f.body[7]) == 0xee); });
    assert(identity_calls == 1 && auth_calls == 1 && will_calls == 1);
    wire.feed({0x20, 2, 0, 4}); ticks(runner); // Authentication rejection triggers fresh providers.
    assert(identity_calls == 2 && auth_calls == 2 && will_calls == 2);
}

void reconnect_and_fault_paths() {
    Wire wire; wire.read_chunk = wire.write_chunk = 4096;
    unsigned ready = 0;
    auto c = client<4>(FakeTransport{&wire}, config([&](SessionState) { ++ready; },
        [](const DisconnectReason&) -> Recovery { return reconnect_now{}; }, persistent_session{}), publish<StateTopic, State>());
    auto runner = c.run(); connect(wire, runner); wire.clear_output();
    auto p = c.publisher_view<StateTopic>();
    assert(p.publish_qos1({example::DeviceId{"x"}}, State{1})); ticks(runner);
    auto id = publish_id(wire.bytes(), 1); wire.clear_output(); wire.closed = true; ticks(runner);
    wire.clear_output(); wire.feed({0x20, 2, 1, 0}); ticks(runner);
    assert(ready == 2 && contains(wire.bytes(), 0x3a));
    assert(publish_id(wire.bytes(), 1) == id); feed_ack(wire, 0x40, id); ticks(runner);
    wire.clear_output();
    unsigned completed = 0; expected<void, Error> result;
    auto waiter = observe(p.publish_qos2({example::DeviceId{"x"}}, State{2}), completed, result);
    ticks(runner); id = publish_id(wire.bytes(), 2); feed_ack(wire, 0x50, id); ticks(runner);
    wire.clear_output(); wire.closed = true; ticks(runner);
    wire.clear_output();
    // Broker can send a saved PUBCOMP immediately after resumed CONNACK,
    // before the client's PUBREL replay is scheduled or finished.
    wire.feed({0x20, 2, 1, 0}); feed_ack(wire, 0x70, id); ticks(runner);
    assert(completed == 1 && result && waiter.done());

    Wire gated; bool gate = false; unsigned failures = 0;
    auto g = client<4>(FakeTransport{&gated}, config([](SessionState) {},
        [&](const DisconnectReason&) -> Recovery {
            ++failures;
            return reconnect_when{[](void* v) { return *static_cast<bool*>(v); }, &gate};
        }));
    auto gr = g.run(); connect(gated, gr); gated.feed({0x30, 0x80, 0x80, 0x80, 0x80}); ticks(gr);
    assert(failures == 1 && gated.connects == 1); gate = true; ticks(gr); assert(gated.connects == 2);
    gated.feed({0x20, 2, 0, 0}); ticks(gr); gate = false;
    gated.feed({0x30, 0xff, 0x7f}); ticks(gr); assert(failures == 2); // Oversized advertised packet.

    Wire draining; draining.read_chunk = draining.write_chunk = 4096;
    unsigned extensions = 0, disconnects = 0;
    auto cfg = Config{[] { return Identity{"drain"}; }, [] { return Credentials{}; }, [](SessionState) {},
        [&](const DisconnectReason& r) -> Recovery { assert(std::holds_alternative<GracefulDisconnect>(r)); ++disconnects; return stop{}; },
        [&]() -> DrainAction { ++extensions; return extend_drain{Millis{20}}; }, buffer_offline<4>{}};
    auto d = client<4>(FakeTransport{&draining}, cfg, publish<StateTopic, State>());
    auto dr = d.run(); connect(draining, dr); draining.clear_output();
    assert(d.publisher_view<StateTopic>().publish_qos1({example::DeviceId{"x"}}, State{1})); ticks(dr);
    id = publish_id(draining.bytes(), 1); d.disconnect(Millis{10});
    ticks(dr, 1, clock() + Millis{10}); assert(extensions == 1 && !disconnects);
    feed_ack(draining, 0x40, id); ticks(dr, 8, clock() + Millis{11}); assert(disconnects == 1);

    // Client owns and frees its coroutine. Exhaustion never falls back to heap.
    std::array<void*, 8> occupied{};
    auto before = detail::frames.in_use();
    for (std::size_t i = before; i < occupied.size(); ++i) {
        occupied[i] = detail::frames.allocate(1024); assert(occupied[i]);
    }
    Wire exhausted;
    auto e = client<4>(FakeTransport{&exhausted}, config([](SessionState) {},
        [](const DisconnectReason&) -> Recovery { return stop{}; }));
    assert(!e.run() && exhausted.connects == 0);
    for (auto v : occupied) if (v) detail::frames.deallocate(v);
    unsigned abrupt_callbacks = 0; Wire abrupt;
    {
        auto a = client<4>(FakeTransport{&abrupt}, config([](SessionState) {},
            [&](const DisconnectReason&) -> Recovery { ++abrupt_callbacks; return stop{}; }));
        auto ar = a.run(); connect(abrupt, ar); abrupt.clear_output();
    }
    assert(abrupt.closed && !abrupt_callbacks && !contains(abrupt.bytes(), 0xe0));
}

int run() {
    basic_and_shutdown(); inbound_and_validation(); bounds_and_cancel();
    persistent_reconnect(); timers_and_rejection(); credentials_and_will(); reconnect_and_fault_paths();
    assert(detail::frames.in_use() == 0);
    std::puts("MQTT tests passed: typed admission, QoS0/1/2, fragmented/coalesced I/O, bounded queues,\n"
              "subscription readiness, decode rejection, duplicate QoS2, observer cancellation,\n"
              "persistent recovery/session loss, keepalive, drain, credentials/Will, frame cleanup.");
    return 0;
}
} // namespace tests

int main(int argc, char** argv) {
    using namespace apsl::mqtt;
    if (argc == 1) return tests::run();
    if (argc != 3 || std::string_view{argv[1]} != "--broker") {
        std::fprintf(stderr, "usage: %s [--broker PORT]\n", argv[0]); return 2;
    }
    unsigned port = 0; std::string_view value{argv[2]};
    auto parsed = std::from_chars(value.data(), value.data() + value.size(), port);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || !port || port > 65535) return 2;
    bool ready = false, finished = false; unsigned disconnected = 0, received = 0;
    auto cfg = tests::config([&](SessionState) { ready = true; },
        [&](const DisconnectReason& reason) -> Recovery {
            finished = true; disconnected = std::holds_alternative<GracefulDisconnect>(reason) ? 1 : 2; return stop{};
        }, ephemeral_session{}, fail_immediately{});
    auto c = client<4>(LinuxTransport{apsl::net::Address{apsl::net::Ipv4Address::loopback(), apsl::net::Port{static_cast<std::uint16_t>(port)}}}, cfg,
        publish<example::StateTopic, example::State>(),
        subscribe<example::CommandTopic, example::State, 2>([&](const example::State&) { ++received; }));
    auto p = c.publisher_view<example::StateTopic>(); auto runner = c.run();
    if (!runner) return 3;
    unsigned complete = 0; expected<void, Error> result; detail::Task waiter;
    bool published = false; auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while (!finished && std::chrono::steady_clock::now() < deadline) {
        runner.resume();
        if (ready && !published) {
            published = true;
            if (!p.publish_qos0({example::DeviceId{"demo"}}, example::State{1}) ||
                !p.publish_qos1({example::DeviceId{"demo"}}, example::State{2})) return 4;
            waiter = tests::observe(p.publish_qos2({example::DeviceId{"demo"}}, example::State{3}), complete, result);
            if (!waiter) return 3;
        }
        if (complete && result) c.disconnect(Millis{2000});
        std::this_thread::sleep_for(Millis{1});
    }
    std::printf("ready=%d qos2_completed=%u received=%u disconnect=%u\n", ready, complete, received, disconnected);
    return ready && complete && result && disconnected == 1 ? 0 : 1;
}
