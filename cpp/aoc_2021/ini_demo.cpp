#include <type_util.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

#include <boost/container/static_vector.hpp>

namespace cfg {

template<size_t N>
struct FixedString {
    char data[N];
    constexpr FixedString(const char (&str)[N]) {
        for (size_t i = 0; i < N; ++i) data[i] = str[i];
    }
};


using In = std::string_view;

enum class IniType {
    Section,
    KeyValue
};

bool to_ini(std::output_iterator<char> auto out, bool const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In & in, bool & b) {
    if (in == "true") {
        b = true;
        return true;
    } else if (in == "false") {
        b = false;
        return true;
    }

    return false;
}
bool is_valid(bool const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::int8_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::int8_t &) { return true; }
bool is_valid(std::int8_t const &) { return true; }

template<typename Out>
bool to_ini(Out & out, std::int16_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::int16_t &) { return true; }
bool is_valid(std::int16_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::int32_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::int32_t &) { return true; }
bool is_valid(std::int32_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::int64_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::int64_t &) { return true; }
bool is_valid(std::int64_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::uint8_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::uint8_t &) { return true; }
bool is_valid(std::uint8_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::uint16_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::uint16_t &) { return true; }
bool is_valid(std::uint16_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::uint32_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::uint32_t &) { return true; }
bool is_valid(std::uint32_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, std::uint64_t const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, std::uint64_t &) { return true; }
bool is_valid(std::uint64_t const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, float const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, float &) { return true; }
bool is_valid(float const &) { return true; }

bool to_ini(std::output_iterator<char> auto out, double const & v) { std::format_to(out, "{}", v); return true; }
bool from_ini(In &, double &) { return true; }
bool is_valid(double const &) { return true; }

// Vector
template<typename T, typename Allocator = std::allocator<T>>
bool to_ini(std::output_iterator<char> auto out, std::vector<T, Allocator> const & v) {

    std::all_of(v.begin(), v.end(), [&](T const & t) { 
        to_ini(out, t);
        std::format_to(out, ", ");
        return true;
    });
    return true;
}
template<typename T, typename Allocator = std::allocator<T>>
bool from_ini(In & in, std::vector<T, Allocator> & v) {
    return std::all_of(v.begin(), v.end(), [&](T & t) { return from_ini(in, t);});
}

template<typename T, typename Allocator = std::allocator<T>>
bool is_valid(std::vector<T, Allocator> const & v) {
    return std::all_of(cbegin(v), cend(v), [](T const & t) { return is_valid(t);});
}

// array
template<typename T, std::size_t Size>
bool to_ini(std::output_iterator<char> auto out, std::array<T, Size> const & v) {
    std::all_of(v.begin(), v.end(), [&](T const & t) { 
        to_ini(out, t);
        std::format_to(out, ", ");
        return true;
    });
    return true;
}
template<typename T, std::size_t Size>
bool from_ini(In & in, std::array<T, Size> & v) {
    return true;
}

template<typename T, std::size_t Size>
bool is_valid(std::array<T, Size> const & v) {
    return std::all_of(cbegin(v), cend(v), [](T const & t) { return is_valid(t);});
}

// chrono
template<typename Rep, typename Period = std::ratio<1>>
bool to_ini(std::output_iterator<char> auto out, std::chrono::duration<Rep, Period> const & v) {
    std::format_to(out, "{}", v);
    return true;
}
template<typename Rep, typename Period = std::ratio<1>>
bool from_ini(In & in, std::chrono::duration<Rep, Period> & v) {
    return true;
}

template<typename Rep, typename Period = std::ratio<1>>
bool is_valid(std::chrono::duration<Rep, Period> v) {
    return true;
}

// boost sttaic vector
template<typename T, std::size_t Size>
bool to_ini(std::output_iterator<char> auto out, boost::container::static_vector<T, Size> const & v) {
    std::all_of(v.begin(), v.end(), [&](T const & t) { 
        to_ini(out, t);
        std::format_to(out, ", ");
        return true;
    });
    return true;
}
template<typename T, std::size_t Size>
bool from_ini(In & in, boost::container::static_vector<T, Size> & v) {
    return std::all_of(v.begin(), v.end(), [&](T & t) { return from_ini(in, t);});
}

template<typename T, std::size_t Size>
bool is_valid(boost::container::static_vector<T, Size> const & v) {
    return std::all_of(v.begin(), v.end(), [](T const & t) { return is_valid(t);});
}

struct DefaultValidator {
    template<typename T>
    bool operator()(T&& t) const noexcept {
        // return true;
        return is_valid(std::forward<T>(t));
    }
};

template<typename T, FixedString Name, typename Validator = DefaultValidator>
struct Parameter {

    using ValueType = T;

    constexpr Parameter() = default;

    constexpr Parameter(T && t) : m_value(std::move(t)) {}
    constexpr Parameter(T const & t) : m_value(t) {}

    constexpr static std::string_view name() { return Name.data;}

    [[nodiscard]] constexpr T const & get() const noexcept {return m_value;}

    [[nodiscard]] constexpr bool set(T const & t) noexcept;
    [[nodiscard]] constexpr bool set(T && t) noexcept;

    constexpr bool validate() const { return Validator{}(this->m_value);}

private:

    T m_value = {};
};

template<typename T, FixedString Name, typename Validator>
constexpr bool Parameter<T, Name, Validator>::set(T const & t) noexcept { 

    if(!Validator{}(t)) {
            return false;
    }

    m_value = t;
    return true;
}

template<typename T, FixedString Name, typename Validator>
constexpr bool Parameter<T, Name, Validator>::set(T && t) noexcept { 
    
    if(!Validator{}(t)) {
            return false;
    }

    m_value = std::move(t);
    return true;
}

template<auto min, auto max>
struct InBetween {
    template<typename T>
    bool operator()(T const & t) const noexcept {
        static_assert(min < max);
        return (T{min} <= t) && (t <= T{max});
    }
};

template<typename Config>
bool validate(Config const & config) {
    return std::apply([&](auto const &... p) {return (p.validate() && ...); }, destructure(config));
}


template<typename Config>
bool to_ini(std::output_iterator<char> auto out, Config const & config) {
    auto to_ini_param = [&](auto const & p){
        std::format_to(out, "{} = ", p.name());
        to_ini(out, p.get());
        std::format_to(out, "\r\n");
        return true;
    };
    return std::apply([&](auto const &... p) {return (to_ini_param(p) && ...); }, destructure(config));
}

} // namespace ini


struct Url {
    std::string address;
};

bool to_ini(std::output_iterator<char> auto out, Url const & url) { 
    std::format_to(out, "\"{}\"", url.address);
    return true;
}

bool from_ini(cfg::In & in, Url & url) { 
    url.address = in;
    return true;
}

bool is_valid(Url const &) { return true; }


struct TimeZone {
    int8_t hours;
    uint8_t minutes;
};

bool to_ini(std::output_iterator<char> auto out, TimeZone const & tz) { 
    std::format_to(out, "{}:{:02}", tz.hours, tz.minutes);
    return true;
}

bool from_ini(cfg::In & sv, TimeZone & tz) { 
    
    auto sep = sv.find(':');
    if(sep == sv.npos) {
        return false;
    }

    if(std::from_chars(sv.begin(), std::next(sv.begin(), sep), tz.hours).ec != std::errc{}) {
        return false;
    }

    if(std::from_chars(std::next(sv.begin(), sep + 1), sv.end(), tz.minutes).ec != std::errc{}) {
        return false;
    }

    return true;
}
bool is_valid(TimeZone const & tz) {
    return cfg::InBetween<-12, 14>{}(tz.hours) && cfg::InBetween<0, 59>{}(tz.minutes);
}

struct Config {
    
    struct Snpt {

        using Milliseconds = std::chrono::milliseconds;

        template<typename T, std::size_t Size>
        using StaticVector = boost::container::static_vector<T, Size>;

        cfg::Parameter<std::vector<Url>, "servers"> servers = std::vector<Url>{Url{"8.8.8.8"}, Url{}};
        cfg::Parameter<bool, "enabled"> enabled = true;
        cfg::Parameter<std::array<Url, 2>, "servers_array"> servers_array = std::array<Url, 2>{Url{"www.google.com"}, Url{}};
        cfg::Parameter<StaticVector<Url, 2>, "servers_static_vector"> servers_static_vector = StaticVector<Url, 2>{Url{"www.google.com"}, Url{}};
        cfg::Parameter<Url, "url"> url = Url{"20"};
        cfg::Parameter<Milliseconds, "poll_seconds", cfg::InBetween<10, 1000>> poll_seconds = Milliseconds{20};
        cfg::Parameter<TimeZone, "time_zone"> time_zone = TimeZone{5, 30};
        cfg::Parameter<Milliseconds, "wait_for_time"> wait_for_time = std::chrono::milliseconds{10000};

    } sntp;
};

namespace cfg {
    
template<typename Config>
constexpr bool set_parameter(Config & cfg, std::string_view name, std::string_view value) {
    
    auto is_set = false;

    std::apply(
        [&](auto &... ps) {
            return ([&]<typename T>(T &p) {
                if(p.name() == name) {

                    typename T::ValueType tmp{};
                    if (from_ini(value, tmp)) {
                        is_set = p.set(std::move(tmp));
                    }
                    
                    return true;
                }

                return false;
            }(ps) || ...);
        },
        destructure(cfg)
    );

    return is_set;
}

template<typename Config>
constexpr auto parameter_names() {
    
    using Tuple = decltype(destructure(std::declval<Config>()));
    constexpr auto size = std::tuple_size_v<Tuple>;

    auto names = std::array<std::string_view, size>{};

    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (..., (names[I] = std::remove_cvref_t<std::tuple_element_t<I, Tuple>>::name()));
    }(std::make_index_sequence<size>{});

    return names;
}

} // namespace cfg

int main(int argc, char ** argv) {

    auto config = Config{};
    cfg::validate(config.sntp);
    
    
    
    static constexpr auto names = cfg::parameter_names<Config::Snpt>();
    for(auto const & n : names) {
        std::cout << n << ", ";
    }
    std::cout << std::endl;

    // std::cout << std::format("Trying to set {} to {} : Result = {}\r\n",
    //     argv[1],
    //     argv[2],
    //     cfg::set_parameter(config.sntp, argv[1], argv[2])
    // );
    std::vector<char> config_char;
    // cfg::to_ini(std::back_inserter(config_char), config.sntp);
    auto back_inserter = std::back_inserter(config_char);
    *back_inserter = 'h';
    *back_inserter = 'e';
    *back_inserter = 'l';
    for(auto const & n : config_char) {
        std::cout << n << ", ";
    }
    std::cout << std::endl;
    auto out_iterator = std::ostreambuf_iterator(std::cout);
    *out_iterator = 'h';
    *out_iterator = 'e';
    *out_iterator = 'l';

    auto in_iterator = std::istream_iterator<char>(std::cin);
    while(true) {
        auto value = *(in_iterator);
        std::cout << std::format("{}[0x{:02x}]\r\n", value, value);
        if(value == EOF || value == '\0') {
            break;
        }
        ++in_iterator;
    }
}