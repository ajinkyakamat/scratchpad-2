#include <array>
#include <cerrno>
#include <chrono>
#include <concepts>
#include <coroutine>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cstdint>
#include <fcntl.h>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace apsl::web {

using Clock = std::chrono::steady_clock;

constexpr std::size_t MAX_CONNECTIONS = 4;
constexpr std::size_t MAX_FRAME_SIZE = 512;
constexpr std::size_t RX_CHUNK_SIZE = 2048;
constexpr std::size_t MAX_REQUEST_SIZE = 8192;

static bool set_nonblocking(int fd) {
    const int flags = ::fcntl(fd, F_GETFL, 0);
    return flags >= 0 && ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

struct Connection;

// -----------------------------------------------------------------------------
// Fixed coroutine frame pool
// -----------------------------------------------------------------------------

class CoroutinePool {
public:
    void* allocate(std::size_t size) noexcept {
        if (size > MAX_FRAME_SIZE)
            return nullptr;

        for (auto& slot : slots_) {
            if (!slot.used) {
                slot.used = true;
                return slot.storage.data();
            }
        }
        return nullptr;
    }

    void deallocate(void* ptr) noexcept {
        for (auto& slot : slots_) {
            if (slot.storage.data() == ptr) {
                slot.used = false;
                return;
            }
        }
    }

private:
    struct Slot {
        alignas(std::max_align_t)
        std::array<std::byte, MAX_FRAME_SIZE> storage{};
        bool used{false};
    };

    std::array<Slot, MAX_CONNECTIONS> slots_{};
};

inline CoroutinePool coroutine_pool;

template<std::size_t FrameLimit>
class WebTask {
public:
    struct promise_type {
        static void* operator new(std::size_t size) noexcept {
            if (size > FrameLimit)
                return nullptr;
            return coroutine_pool.allocate(size);
        }

        static void operator delete(void* ptr, std::size_t) noexcept {
            coroutine_pool.deallocate(ptr);
        }

        static WebTask get_return_object_on_allocation_failure() noexcept {
            return {};
        }

        WebTask get_return_object() noexcept {
            return WebTask{
                std::coroutine_handle<promise_type>::from_promise(*this)};
        }

        std::suspend_never initial_suspend() const noexcept { return {}; }
        std::suspend_always final_suspend() const noexcept { return {}; }
        void return_void() const noexcept {}
        void unhandled_exception() const noexcept { std::terminate(); }
    };

    WebTask() = default;

    explicit WebTask(std::coroutine_handle<promise_type> handle)
        : handle_{handle} {}

    WebTask(WebTask&& other) noexcept
        : handle_{std::exchange(other.handle_, {})} {}

    WebTask& operator=(WebTask&& other) noexcept {
        if (this != &other) {
            if (handle_)
                handle_.destroy();
            handle_ = std::exchange(other.handle_, {});
        }
        return *this;
    }

    WebTask(const WebTask&) = delete;
    WebTask& operator=(const WebTask&) = delete;

    ~WebTask() {
        if (handle_)
            handle_.destroy();
    }

    explicit operator bool() const noexcept {
        return static_cast<bool>(handle_);
    }

    std::coroutine_handle<> release() noexcept {
        return std::exchange(handle_, {});
    }

private:
    std::coroutine_handle<promise_type> handle_{};
};

template<typename T>
struct is_web_task : std::false_type {};

template<std::size_t N>
struct is_web_task<WebTask<N>> : std::true_type {};

template<typename T>
inline constexpr bool is_web_task_v =
    is_web_task<std::remove_cvref_t<T>>::value;

// -----------------------------------------------------------------------------
// HTTP/application types
// -----------------------------------------------------------------------------

enum class Method {
    Get,
    Post,
    Unknown
};

struct Request {
    Method method{Method::Unknown};
    std::string_view path;
    std::string_view content_type;
    std::string_view body;
};

enum class ContentType {
    TextPlain,
    TextHtml,
    ApplicationJson
};

constexpr std::string_view content_type_name(ContentType type) {
    switch (type) {
        case ContentType::TextPlain:       return "text/plain";
        case ContentType::TextHtml:        return "text/html";
        case ContentType::ApplicationJson: return "application/json";
    }
    return "application/octet-stream";
}

struct Response {
    int status{200};
    ContentType content_type{ContentType::TextPlain};
    std::string body;
};

constexpr std::string_view reason_phrase(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 413: return "Payload Too Large";
        case 415: return "Unsupported Media Type";
        case 500: return "Internal Server Error";
        case 503: return "Service Unavailable";
        default:  return "Error";
    }
}

struct Connection {
    struct PendingWrite {
        std::array<std::string_view, 3> parts{};
        std::size_t count{0};
        std::size_t index{0};
        std::size_t offset{0};
        std::coroutine_handle<> continuation{};
        bool active{false};
        bool success{true};
    };

    int fd{-1};
    std::string rx;
    std::array<char, 256> tx_scratch{};
    std::coroutine_handle<> task{};
    Clock::time_point wake_at{Clock::time_point::max()};
    PendingWrite pending_write{};
    bool close_when_task_finishes{true};

    bool active() const noexcept { return fd >= 0; }

    void attach(int socket) {
        reset();
        fd = socket;
        rx.reserve(MAX_REQUEST_SIZE);
    }

    void reset() {
        if (task) {
            task.destroy();
            task = {};
        }
        if (fd >= 0) {
            ::close(fd);
            fd = -1;
        }
        rx.clear();
        wake_at = Clock::time_point::max();
        pending_write = {};
        close_when_task_finishes = true;
    }
};

inline bool pump_pending_write(Connection& connection) noexcept {
    auto& pending = connection.pending_write;

    while (pending.index < pending.count) {
        auto part = pending.parts[pending.index];
        part.remove_prefix(pending.offset);

        if (part.empty()) {
            ++pending.index;
            pending.offset = 0;
            continue;
        }

        const auto n = ::send(
            connection.fd,
            part.data(),
            part.size(),
            MSG_NOSIGNAL);

        if (n > 0) {
            pending.offset += static_cast<std::size_t>(n);
            continue;
        }

        if (n < 0 && errno == EINTR)
            continue;

        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return false;

        pending.success = false;
        pending.active = false;
        return true;
    }

    pending.success = true;
    pending.active = false;
    return true;
}

// -----------------------------------------------------------------------------
// Context: the only runtime handle exposed to application endpoints
// -----------------------------------------------------------------------------

class Context {
public:
    explicit Context(Connection& connection) : connection_{&connection} {}

    struct SleepAwaiter {
        Connection* connection;
        std::chrono::milliseconds duration;

        bool await_ready() const noexcept { return duration.count() == 0; }

        void await_suspend(std::coroutine_handle<>) const noexcept {
            connection->wake_at = Clock::now() + duration;
        }

        void await_resume() const noexcept {}
    };

    class SendAwaiter {
    public:
        explicit SendAwaiter(Connection& connection) noexcept
            : connection_{&connection} {}

        bool await_ready() const noexcept {
            return !connection_->pending_write.active;
        }

        void await_suspend(std::coroutine_handle<> continuation) const noexcept {
            connection_->pending_write.continuation = continuation;
            connection_->wake_at = Clock::time_point::max();
        }

        bool await_resume() const noexcept {
            return connection_->pending_write.success;
        }

    private:
        Connection* connection_;
    };

    SleepAwaiter sleep_for(std::chrono::milliseconds duration) const noexcept {
        return SleepAwaiter{connection_, duration};
    }

    SendAwaiter send(std::string_view data) const noexcept {
        prepare_write({data, {}, {}}, 1);
        return SendAwaiter{*connection_};
    }

    SendAwaiter begin_chunked(
        ContentType content_type = ContentType::TextPlain,
        int status = 200) const {
        const auto mime = content_type_name(content_type);
        const auto reason = reason_phrase(status);
        const int n = std::snprintf(
            connection_->tx_scratch.data(),
            connection_->tx_scratch.size(),
            "HTTP/1.1 %d %.*s\r\n"
            "Content-Type: %.*s\r\n"
            "Transfer-Encoding: chunked\r\n"
            "Connection: close\r\n"
            "\r\n",
            status,
            static_cast<int>(reason.size()), reason.data(),
            static_cast<int>(mime.size()), mime.data());

        if (n <= 0 || static_cast<std::size_t>(n) >= connection_->tx_scratch.size()) {
            connection_->pending_write = {};
            connection_->pending_write.success = false;
            return SendAwaiter{*connection_};
        }

        prepare_write({
            std::string_view{
                connection_->tx_scratch.data(),
                static_cast<std::size_t>(n)},
            {}, {}}, 1);
        return SendAwaiter{*connection_};
    }

    SendAwaiter send_chunk(std::string_view text) const {
        const int n = std::snprintf(
            connection_->tx_scratch.data(),
            connection_->tx_scratch.size(),
            "%zx\r\n",
            text.size());

        if (n <= 0 || static_cast<std::size_t>(n) >= connection_->tx_scratch.size()) {
            connection_->pending_write = {};
            connection_->pending_write.success = false;
            return SendAwaiter{*connection_};
        }

        prepare_write({
            std::string_view{
                connection_->tx_scratch.data(),
                static_cast<std::size_t>(n)},
            text,
            "\r\n"}, 3);
        return SendAwaiter{*connection_};
    }

    SendAwaiter end_chunked() const noexcept {
        prepare_write({"0\r\n\r\n", {}, {}}, 1);
        return SendAwaiter{*connection_};
    }

    SendAwaiter begin_response(const Response& response) const {
        const auto mime = content_type_name(response.content_type);
        const auto reason = reason_phrase(response.status);
        const int n = std::snprintf(
            connection_->tx_scratch.data(),
            connection_->tx_scratch.size(),
            "HTTP/1.1 %d %.*s\r\n"
            "Content-Type: %.*s\r\n"
            "Content-Length: %zu\r\n"
            "Connection: close\r\n"
            "\r\n",
            response.status,
            static_cast<int>(reason.size()), reason.data(),
            static_cast<int>(mime.size()), mime.data(),
            response.body.size());

        if (n <= 0 || static_cast<std::size_t>(n) >= connection_->tx_scratch.size()) {
            connection_->pending_write = {};
            connection_->pending_write.success = false;
            return SendAwaiter{*connection_};
        }

        prepare_write({
            std::string_view{
                connection_->tx_scratch.data(),
                static_cast<std::size_t>(n)},
            {}, {}}, 1);
        return SendAwaiter{*connection_};
    }

    void close_when_done() const noexcept {
        connection_->close_when_task_finishes = true;
    }

private:
    void prepare_write(
        std::array<std::string_view, 3> parts,
        std::size_t count) const noexcept {
        auto& pending = connection_->pending_write;
        pending.parts = parts;
        pending.count = count;
        pending.index = 0;
        pending.offset = 0;
        pending.continuation = {};
        pending.active = true;
        pending.success = true;
        (void)pump_pending_write(*connection_);
    }

    Connection* connection_;
};

inline WebTask<512> send_response_task(Context context, Response response) {
    context.close_when_done();

    if (!co_await context.begin_response(response))
        co_return;

    if (!response.body.empty())
        (void)co_await context.send(response.body);
}

inline bool attach_task(Connection& connection, WebTask<512>&& task) {
    if (!task)
        return false;

    auto handle = task.release();
    if (handle.done()) {
        handle.destroy();
        connection.reset();
        return true;
    }

    connection.task = handle;
    return true;
}

template<std::size_t N>
inline bool attach_task(Connection& connection, WebTask<N>&& task) {
    if (!task)
        return false;

    auto handle = task.release();
    if (handle.done()) {
        handle.destroy();
        if (connection.close_when_task_finishes)
            connection.reset();
        return true;
    }

    connection.task = handle;
    return true;
}

inline bool start_response(Connection& connection, Response response) {
    return attach_task(
        connection,
        send_response_task(Context{connection}, std::move(response)));
}

// -----------------------------------------------------------------------------
// Compile-time endpoints + routes
// -----------------------------------------------------------------------------

template<std::size_t N>
struct FixedString {
    char value[N]{};

    constexpr FixedString(const char (&str)[N]) {
        for (std::size_t i = 0; i < N; ++i)
            value[i] = str[i];
    }

    constexpr operator std::string_view() const {
        return {value, N - 1};
    }
};

template<std::size_t N>
FixedString(const char (&)[N]) -> FixedString<N>;

template<typename Endpoint>
concept WebEndpoint = requires(std::string_view body) {
    { Endpoint::Mime_Type } -> std::convertible_to<std::string_view>;
    typename Endpoint::request_type;
    { Endpoint::parse(body) }
        -> std::same_as<std::optional<typename Endpoint::request_type>>;
};

template<typename Endpoint>
using endpoint_result_t = std::invoke_result_t<
    decltype(&Endpoint::handle), Context, typename Endpoint::request_type>;

template<typename Endpoint, typename Result>
concept HasSerializer = requires(Result&& result) {
    { Endpoint::serialize(std::forward<Result>(result)) }
        -> std::same_as<Response>;
};

template<Method M, FixedString Path, WebEndpoint Endpoint>
struct Route {
    using request_type = typename Endpoint::request_type;
    using result_type = endpoint_result_t<Endpoint>;

    static constexpr bool returns_response =
        std::is_same_v<std::remove_cvref_t<result_type>, Response>;
    static constexpr bool returns_task = is_web_task_v<result_type>;
    static constexpr bool has_serializer = HasSerializer<Endpoint, result_type>;

    static_assert(
        returns_response || returns_task || has_serializer,
        "endpoint handle() must return Response, WebTask<N>, or a type accepted by Endpoint::serialize()");

    bool matches(const Request& request) const {
        return request.method == M && request.path == std::string_view{Path};
    }

    bool dispatch(Connection& connection, const Request& request) const {
        if (!matches(request))
            return false;

        Context context{connection};

        if (!Endpoint::Mime_Type.empty() &&
            request.content_type != Endpoint::Mime_Type) {
            if (!start_response(connection, {
                    415,
                    ContentType::TextPlain,
                    "unsupported media type\n"}))
                connection.reset();
            return true;
        }

        auto payload = Endpoint::parse(request.body);
        if (!payload) {
            if (!start_response(connection, {
                    400,
                    ContentType::TextPlain,
                    "bad request\n"}))
                connection.reset();
            return true;
        }

        if constexpr (returns_task) {
            auto task = Endpoint::handle(context, std::move(*payload));
            if (!task) {
                if (!start_response(connection, {
                        500,
                        ContentType::TextPlain,
                        "coroutine allocation failed\n"}))
                    connection.reset();
                return true;
            }
            if (!attach_task(connection, std::move(task)))
                connection.reset();
        } else if constexpr (returns_response) {
            auto response = Endpoint::handle(context, std::move(*payload));
            if (!start_response(connection, std::move(response)))
                connection.reset();
        } else {
            auto result = Endpoint::handle(context, std::move(*payload));
            auto response = Endpoint::serialize(std::move(result));
            if (!start_response(connection, std::move(response)))
                connection.reset();
        }

        return true;
    }
};

template<FixedString Path, WebEndpoint Endpoint>
constexpr auto get() {
    return Route<Method::Get, Path, Endpoint>{};
}

template<FixedString Path, WebEndpoint Endpoint>
constexpr auto post() {
    return Route<Method::Post, Path, Endpoint>{};
}

template<typename... Routes>
class Router {
public:
    constexpr explicit Router(Routes... routes)
        : routes_{std::move(routes)...} {}

    void dispatch(Connection& connection, const Request& request) const {
        bool matched = false;
        std::apply(
            [&](const auto&... route) {
                ((matched = matched || route.dispatch(connection, request)), ...);
            },
            routes_);

        if (!matched && connection.active()) {
            if (!start_response(
                    connection,
                    {404, ContentType::TextPlain, "not found\n"}))
                connection.reset();
        }
    }

private:
    std::tuple<Routes...> routes_;
};

template<typename... Routes>
Router(Routes...) -> Router<Routes...>;

template<typename... Routes>
constexpr auto routes(Routes... route) {
    return Router<Routes...>{std::move(route)...};
}

// -----------------------------------------------------------------------------
// HTTP parser. It parses HTTP only; endpoint payload parsing happens later.
// -----------------------------------------------------------------------------

class HttpParser {
public:
    static std::optional<Request> parse(std::string& buffer) {
        const auto header_end = buffer.find("\r\n\r\n");
        if (header_end == std::string::npos)
            return std::nullopt;

        const auto first_line_end = buffer.find("\r\n");
        if (first_line_end == std::string::npos)
            return std::nullopt;

        const std::string_view first_line{buffer.data(), first_line_end};
        const auto first_space = first_line.find(' ');
        if (first_space == std::string_view::npos)
            return Request{};
        const auto second_space = first_line.find(' ', first_space + 1);
        if (second_space == std::string_view::npos)
            return Request{};

        Method method = Method::Unknown;
        const auto method_text = first_line.substr(0, first_space);
        if (method_text == "GET")
            method = Method::Get;
        else if (method_text == "POST")
            method = Method::Post;

        const auto path = first_line.substr(
            first_space + 1,
            second_space - first_space - 1);

        const std::string_view headers{
            buffer.data() + first_line_end + 2,
            header_end - first_line_end - 2};

        const auto content_length_text = header_value(headers, "Content-Length:");
        const auto content_length = parse_size(content_length_text);
        if (!content_length)
            return Request{};

        auto content_type = header_value(headers, "Content-Type:");
        if (const auto semicolon = content_type.find(';');
            semicolon != std::string_view::npos) {
            content_type = content_type.substr(0, semicolon);
        }

        const std::size_t body_start = header_end + 4;
        if (*content_length > MAX_REQUEST_SIZE ||
            body_start > MAX_REQUEST_SIZE ||
            *content_length > MAX_REQUEST_SIZE - body_start) {
            return Request{Method::Unknown, {}, {}, {}};
        }

        if (buffer.size() < body_start + *content_length)
            return std::nullopt;

        return Request{
            .method = method,
            .path = path,
            .content_type = content_type,
            .body = std::string_view{
                buffer.data() + body_start,
                *content_length}
        };
    }

private:
    static std::string_view header_value(
        std::string_view headers,
        std::string_view key) {
        std::size_t line_start = 0;
        while (line_start < headers.size()) {
            const auto line_end = headers.find("\r\n", line_start);
            const auto line = headers.substr(
                line_start,
                line_end == std::string_view::npos
                    ? headers.size() - line_start
                    : line_end - line_start);

            if (line.starts_with(key)) {
                auto value = line.substr(key.size());
                while (!value.empty() && value.front() == ' ')
                    value.remove_prefix(1);
                return value;
            }

            if (line_end == std::string_view::npos)
                break;
            line_start = line_end + 2;
        }
        return {};
    }

    static std::optional<std::size_t> parse_size(std::string_view text) {
        if (text.empty())
            return std::size_t{0};

        std::size_t value = 0;
        for (const char c : text) {
            if (c < '0' || c > '9')
                return std::nullopt;
            const auto digit = static_cast<std::size_t>(c - '0');
            if (value > (MAX_REQUEST_SIZE - digit) / 10)
                return std::nullopt;
            value = value * 10 + digit;
        }
        return value;
    }
};

// -----------------------------------------------------------------------------
// Listener + connection table
// -----------------------------------------------------------------------------

class Listener {
public:
    Listener() = default;
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;

    ~Listener() {
        if (fd_ >= 0)
            ::close(fd_);
    }

    bool open(std::uint16_t port) {
        fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (fd_ < 0)
            return false;

        int yes = 1;
        ::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(port);

        if (::bind(
                fd_,
                reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) < 0)
            return false;

        if (::listen(fd_, static_cast<int>(MAX_CONNECTIONS)) < 0)
            return false;

        return set_nonblocking(fd_);
    }

    int fd() const noexcept { return fd_; }

    int accept_one() const {
        return ::accept(fd_, nullptr, nullptr);
    }

private:
    int fd_{-1};
};

class ConnectionTable {
public:
    Connection* acquire(int fd) {
        for (auto& connection : connections_) {
            if (!connection.active()) {
                connection.attach(fd);
                return &connection;
            }
        }
        return nullptr;
    }

    auto begin() noexcept { return connections_.begin(); }
    auto end() noexcept { return connections_.end(); }
    auto begin() const noexcept { return connections_.begin(); }
    auto end() const noexcept { return connections_.end(); }

    Connection& operator[](std::size_t index) noexcept {
        return connections_[index];
    }

    constexpr std::size_t size() const noexcept {
        return connections_.size();
    }

private:
    std::array<Connection, MAX_CONNECTIONS> connections_{};
};

// -----------------------------------------------------------------------------
// Server owns the host plumbing. Router/endpoint API remains unchanged.
// -----------------------------------------------------------------------------

template<typename RouterT>
class Server {
public:
    explicit constexpr Server(RouterT router)
        : router_{std::move(router)} {}

    int run(std::uint16_t port = 8080) {
        if (!listener_.open(port)) {
            std::perror("listen");
            return 1;
        }

        std::printf("listening on http://127.0.0.1:%u\n", port);

        while (running_)
            run_once();

        return 0;
    }

    void stop() noexcept { running_ = false; }

private:
    void run_once() {
        std::array<pollfd, 1 + MAX_CONNECTIONS> pollfds{};
        pollfds[0] = pollfd{listener_.fd(), POLLIN, 0};

        int timeout_ms = 1000;
        const auto now = Clock::now();

        for (std::size_t i = 0; i < connections_.size(); ++i) {
            auto& connection = connections_[i];
            if (!connection.active()) {
                pollfds[i + 1] = pollfd{-1, 0, 0};
                continue;
            }

            short events = 0;
            if (connection.pending_write.active)
                events |= POLLOUT;
            else if (!connection.task)
                events |= POLLIN;

            pollfds[i + 1] = pollfd{connection.fd, events, 0};

            if (connection.task &&
                !connection.pending_write.active &&
                connection.wake_at != Clock::time_point::max()) {
                const auto remaining =
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        connection.wake_at - now);
                const int candidate = remaining.count() <= 0
                    ? 0
                    : static_cast<int>(remaining.count());
                if (candidate < timeout_ms)
                    timeout_ms = candidate;
            }
        }

        const int ready = ::poll(pollfds.data(), pollfds.size(), timeout_ms);
        if (ready < 0) {
            if (errno != EINTR)
                std::perror("poll");
            return;
        }

        if (pollfds[0].revents & POLLIN)
            accept_ready_clients();

        service_writable_clients(pollfds);
        service_readable_clients(pollfds);
        resume_ready_tasks();
    }

    void accept_ready_clients() {
        while (true) {
            const int client_fd = listener_.accept_one();
            if (client_fd < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    return;
                if (errno == EINTR)
                    continue;
                std::perror("accept");
                return;
            }

            if (!set_nonblocking(client_fd)) {
                ::close(client_fd);
                continue;
            }

            if (!connections_.acquire(client_fd)) {
                overflow_connection_.attach(client_fd);
                const char busy[] =
                    "HTTP/1.1 503 Service Unavailable\r\n"
                    "Content-Type: text/plain\r\n"
                    "Content-Length: 12\r\n"
                    "Connection: close\r\n\r\n"
                    "server busy\n";
                (void)::send(
                    client_fd,
                    busy,
                    sizeof(busy) - 1,
                    MSG_NOSIGNAL);
                overflow_connection_.reset();
            }
        }
    }


    void finish_or_resume_task(Connection& connection) {
        if (!connection.task)
            return;

        if (connection.task.done()) {
            connection.task.destroy();
            connection.task = {};
            if (connection.close_when_task_finishes)
                connection.reset();
            return;
        }

        connection.task.resume();

        if (connection.task && connection.task.done()) {
            connection.task.destroy();
            connection.task = {};
            if (connection.close_when_task_finishes)
                connection.reset();
        }
    }

    void service_writable_clients(
        const std::array<pollfd, 1 + MAX_CONNECTIONS>& pollfds) {
        for (std::size_t i = 0; i < connections_.size(); ++i) {
            auto& connection = connections_[i];
            if (!connection.active() || !connection.pending_write.active)
                continue;

            const auto events = pollfds[i + 1].revents;
            if (events & (POLLERR | POLLHUP | POLLNVAL)) {
                connection.reset();
                continue;
            }

            if (!(events & POLLOUT))
                continue;

            if (!pump_pending_write(connection))
                continue;

            if (!connection.pending_write.success) {
                connection.close_when_task_finishes = true;
            }

            finish_or_resume_task(connection);
        }
    }

    void service_readable_clients(
        const std::array<pollfd, 1 + MAX_CONNECTIONS>& pollfds) {
        for (std::size_t i = 0; i < connections_.size(); ++i) {
            auto& connection = connections_[i];
            if (!connection.active() || connection.task)
                continue;

            const auto events = pollfds[i + 1].revents;
            if (events & (POLLERR | POLLHUP | POLLNVAL)) {
                connection.reset();
                continue;
            }

            if (!(events & POLLIN))
                continue;

            char buffer[RX_CHUNK_SIZE];
            const auto n = ::recv(connection.fd, buffer, sizeof(buffer), 0);

            if (n > 0) {
                if (connection.rx.size() + static_cast<std::size_t>(n) >
                    MAX_REQUEST_SIZE) {
                    if (!start_response(connection, {
                            413,
                            ContentType::TextPlain,
                            "request too large\n"}))
                        connection.reset();
                    continue;
                }

                connection.rx.append(buffer, static_cast<std::size_t>(n));
                if (auto request = HttpParser::parse(connection.rx)) {
                    if (request->method == Method::Unknown) {
                        if (!start_response(connection, {
                                400,
                                ContentType::TextPlain,
                                "bad request\n"}))
                            connection.reset();
                    } else {
                        router_.dispatch(connection, *request);
                    }
                }
            } else if (n == 0) {
                connection.reset();
            } else if (errno != EINTR &&
                       errno != EAGAIN &&
                       errno != EWOULDBLOCK) {
                connection.reset();
            }
        }
    }

    void resume_ready_tasks() {
        const auto now = Clock::now();

        for (auto& connection : connections_) {
            if (!connection.active() || !connection.task)
                continue;

            if (connection.pending_write.active)
                continue;

            if (connection.wake_at > now)
                continue;

            connection.wake_at = Clock::time_point::max();
            finish_or_resume_task(connection);
        }
    }

    RouterT router_;
    Listener listener_;
    ConnectionTable connections_;
    Connection overflow_connection_{};
    bool running_{true};
};

template<typename RouterT>
Server(RouterT) -> Server<RouterT>;

} // namespace apsl::web

// -----------------------------------------------------------------------------
// Application
// -----------------------------------------------------------------------------

using namespace std::chrono_literals;
using namespace apsl::web;


struct Home {
    static constexpr std::string_view Mime_Type = "";
    using request_type = std::string_view;

    static std::optional<request_type> parse(std::string_view) {
        return std::string_view{};
    }

    static Response handle(Context, request_type) {
        return {
            .status = 200,
            .content_type = ContentType::TextHtml,
            .body = R"HTML(<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>APSL Web Demo</title>
  <style>
    body { font-family: system-ui, sans-serif; max-width: 720px; margin: 4rem auto; padding: 0 1rem; }
    .card { border: 1px solid #ccc; border-radius: 12px; padding: 1.5rem; }
    #clock { font: 2rem ui-monospace, monospace; margin: 1rem 0; }
    #status { color: #666; }
  </style>
</head>
<body>
  <div class="card">
    <h1>APSL Web Demo</h1>
    <p>Live updates from a coroutine-backed HTTP stream:</p>
    <div id="clock">waiting...</div>
    <div id="status">connecting</div>
  </div>

  <script>
    async function runClock() {
      const clock = document.getElementById('clock');
      const status = document.getElementById('status');

      try {
        const response = await fetch('/clock');
        if (!response.ok || !response.body)
          throw new Error(`HTTP ${response.status}`);

        status.textContent = 'streaming';
        const reader = response.body.getReader();
        const decoder = new TextDecoder();
        let pending = '';

        while (true) {
          const { value, done } = await reader.read();
          if (done) break;

          pending += decoder.decode(value, { stream: true });
          const lines = pending.split('\n');
          pending = lines.pop();

          for (const line of lines) {
            if (line)
              clock.textContent = line;
          }
        }

        status.textContent = 'stream complete';
      } catch (error) {
        status.textContent = `error: ${error.message}`;
      }
    }

    runClock();
  </script>
</body>
</html>)HTML"
        };
    }
};

struct Echo {
    static constexpr std::string_view Mime_Type = "text/plain";
    using request_type = std::string_view;

    static std::optional<request_type> parse(std::string_view body) {
        return body;
    }

    static std::string handle(Context, request_type body) {
        return std::string{body};
    }

    static Response serialize(std::string body) {
        return {
            .status = 200,
            .content_type = ContentType::TextPlain,
            .body = std::move(body)
        };
    }
};

struct ClockStream {
    static constexpr std::string_view Mime_Type = "";
    using request_type = std::string_view;

    static std::optional<request_type> parse(std::string_view) {
        return std::string_view{};
    }

    static WebTask<512> handle(Context context, request_type) {
        if (!co_await context.begin_chunked(ContentType::TextPlain))
            co_return;

        for (int tick = 1; tick <= 5; ++tick) {
            co_await context.sleep_for(1s);

            const auto now = std::chrono::system_clock::now();
            const std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm tm{};
            localtime_r(&t, &tm);

            char time_text[64];
            std::strftime(time_text, sizeof(time_text), "%H:%M:%S", &tm);

            char line[96];
            const int n = std::snprintf(
                line, sizeof(line), "tick %d: %s\n", tick, time_text);
            if (n <= 0)
                co_return;

            if (!co_await context.send_chunk(
                    std::string_view{line, static_cast<std::size_t>(n)}))
                co_return;
        }

        (void)co_await context.end_chunked();
    }
};

constexpr auto router = routes(
    get<"/", Home>(),
    post<"/echo", Echo>(),
    get<"/clock", ClockStream>()
);

int main(int argc, char** argv) {
    const auto port = static_cast<std::uint16_t>(
        argc > 1 ? std::atoi(argv[1]) : 8080);

    Server server{router};

    std::printf("  open http://127.0.0.1:%u/\n", port);
    std::printf("  curl -X POST -H 'Content-Type: text/plain' --data 'hello' http://127.0.0.1:%u/echo\n", port);
    std::printf("  curl -N http://127.0.0.1:%u/clock\n", port);

    return server.run(port);
}