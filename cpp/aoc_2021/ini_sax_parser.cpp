#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numeric>
#include <optional>
#include <sstream>
#include <string_view>
#include <tuple>
#include <utility>


template<size_t N>
struct FixedString {
    char data[N];
    constexpr FixedString(const char (&str)[N]) {
        for (size_t i = 0; i < N; ++i) data[i] = str[i];
    }
};

enum class IniType {
    Section,
    KeyValue
};

template<typename T, FixedString Name>
struct Parameter {
    
    constexpr static std::string_view key_{Name.data};
    constexpr static IniType type_ = IniType::KeyValue;

    Parameter() = default;

    Parameter(T && t) : value(std::move(t)) {}
    Parameter(T const & t) : value(t) {}

    operator T&() { return value; }
    operator T const & () const { return value; }

    T value = {};
};

#define PARAM(TYPE, NAME) Parameter<TYPE, #NAME> NAME

#define SECTION(NAME, VALUES) \
struct NAME ## _t {    \
    constexpr static std::string_view key_{#NAME};  \
    constexpr static IniType type_ = IniType::Section; \
    VALUES \
} NAME = {};


struct Config {
    SECTION(hi,
        PARAM(int, foo2) = 0;
        PARAM(float, bar2) = 0.0f;
    );    
    SECTION(he_llo,
        PARAM(int, fo_o1) = 0;
        PARAM(float, bar1) = 0.0f;
        PARAM(std::string, baz1) = std::string{};
    );  
};

Config g_config;

void print() {

}

namespace detail {
template<class T, class... Args>
auto is_aggregrate_constructible(int) -> decltype(void(T{std::declval<Args>()...}), std::true_type{});

template<class, class...>
auto is_aggregrate_constructible(...) -> std::false_type;
}
template<class T, class... Args>
using is_aggregrate_constructible = decltype(detail::is_aggregrate_constructible<T, Args...>(0));

template<class T, class... Args>
static constexpr bool is_aggregrate_constructible_v = is_aggregrate_constructible<T, Args...>::value;

/**
 * @brief Type that can covert to any given type used as a compile time placeholder
 */
struct AnyType {
    template<class T>
    constexpr operator T(); // non explicit
};

template<typename T>
constexpr auto destructure(T &&t) noexcept {
    
    using Type = std::decay_t<T>;
    using AT = AnyType;
    if constexpr(!std::is_aggregate_v<Type>) {
        static_assert(false, "Only aggregate types a can be converted to tuple");
        return 0;
    } else

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        static_assert(false, "Max limit of 15 member variables reached");
        return 0;
    } else

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7, m8] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7, m8);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6, m7] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6, m7);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5, m6] = t;
        return std::tie(m0, m1, m2, m3, m4, m5, m6);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4, m5] = t;
        return std::tie(m0, m1, m2, m3, m4, m5);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3, m4] = t;
        return std::tie(m0, m1, m2, m3, m4);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT, AT>) {
        auto& [m0, m1, m2, m3] = t;
        return std::tie(m0, m1, m2, m3);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT, AT>) {
        auto& [m0, m1, m2] = t;
        return std::tie(m0, m1, m2);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT, AT>) {
        auto& [m0, m1] = t;
        return std::tie(m0, m1);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AT>) {
        auto& [m0] = t;
        return std::tie(m0);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type>) {
        return std::tie();
    } else {
        return 0;
    }
}



bool is_horizontal_space(char c) {
    return c == ' ' || c == '\t';
}

struct InputStream2 {
public:
    
    InputStream2() {
        m_file = fopen("/home/ajinkya/src/scratchpad/cpp/test.ini", "r");
        get();
    };

    using value_type = char;
    using difference_type = std::ptrdiff_t;
    using iterator_concept = std::input_iterator_tag;


    char operator*() const {
        return m_current_character;
    }

    InputStream2 & operator++() {
        get();
        return *this;
    }

    void operator++(int) { ++*this; }
    bool operator==(std::default_sentinel_t) const {
        return true;
    }


private:

    int get() {
        auto c = fgetc(m_file);
        if (c == '\r' ) {
            m_column = 1;
        } else if (c == '\n') {
            m_column = 1;
            m_line += 1;
        } else {
            m_column += 1; 
        }
        return std::exchange(m_current_character, c);
    }

    size_t m_line = 1;
    size_t m_column = 1;
    int m_current_character;
    FILE* m_file;
};

auto skip_whitespace(std::input_iterator auto & is) {
    for(char c = *is; std::isspace(c); c = *is) {
        ++is;
    }
    return is;
}

template<typename F, typename Tuple, typename UnaryPred>
constexpr decltype(auto) apply_if_else(Tuple&& t , UnaryPred p, F&& f) {

    auto invoke_if = [&](auto & e) {
        if (p(e)) {
            f(e);
            return true;
        } 
        return false;
    };

    std::apply([&](auto &&... es) { return (invoke_if(es) || ...);}, t);
}

bool read_value(std::input_iterator auto & is, int & t) {
    
    auto c = *is;
    auto sign = 1;

    if (c == '+') {
        sign = 1;
        ++is;
    } else if (c == '-') {
        sign = -1;
        ++is;
    } else if (!isdigit(c)) {
        return false;
    }

    t = 0;
    for(c = *is; std::isdigit(c); c = *is) {
        ++is;
        t = 10*t + (c - '0');
    }
    t *= sign;
    return true;
}

bool read_value(std::input_iterator auto & is, float & t) {
    auto c = *is;
    auto sign = 1;

    if (c == '+') {
        sign = 1;
        ++is;
    } else if (c == '-') {
        sign = -1;
        ++is;
    } else if (!isdigit(c)) {
        return false;
    }

    t = 0;
    
    for(c = *is; std::isdigit(c); c = *is) {
        t = 10*t + (c - '0');
        ++is;
    }
    if(c == '.') {
        ++is;
        double denominator_part = 1;
        for(c = *is; std::isdigit(c); c = *is) {
            ++is;
            denominator_part *= 10;
            t += (c - '0')/denominator_part;
        }
    }

    
    t *= sign;
    return true;
}


bool read_value(std::input_iterator auto & is, std::string & t) {

    if (*is != '"') {
        return false;
    }
    ++is;

    for(auto c = *is; c != '"'; c = *is) {

        if (c == '\\') {
            ++is;
            c = *is;
            switch (c) {
                case '\\': t.push_back('\\'); break;
                case '"': t.push_back('"'); break;
                case 'b': t.push_back('\b'); break;
                case 'f': t.push_back('\f'); break;
                case 'n': t.push_back('\n'); break; 
                case 'r': t.push_back('\r'); break;
                case 't': t.push_back('\t'); break;
                case 'v': t.push_back('\t'); break;
                default:
                    return false;
            }
            ++is;
            continue;
        }

        if(c == '\n') {
            return false;
        }

        t.push_back(c);
        ++is;
        
    }
    ++is;
    
    return true;
}

bool is_valid_key_character(char c) {
    return std::isalnum(c) || c == '_';
}

using Key = std::string;

bool read_key(std::input_iterator auto & is, Key & key) {

    for(char c = *is; is_valid_key_character(c); c = *is) {
        ++is;
        key.push_back(c);
    }
    return true;
}

bool has_next_key_value(std::input_iterator auto & is) {

    skip_whitespace(is);

    char c = *is;
    return is_valid_key_character(c);
}

auto skip_horizontal_whitespace(std::input_iterator auto & is) {
    for(char c = *is; is_horizontal_space(c); c = *is) {
        ++is;
    }
    return is;
}


auto skip_comment(std::input_iterator auto & is) {

    char c = *skip_whitespace(is);
    if(!(c == '#' || c == ';')) {
        return is;
    }

    do {
        c = *++is;
    } while(c != '\n');


    return is;
}

bool consume_key_value_seperator(std::input_iterator auto & is) {

    if (*skip_horizontal_whitespace(is) != '=') {
        return false;
    }

    skip_horizontal_whitespace(++is);
    return true;
}

bool has_new_line(std::input_iterator auto & is){
    auto ch = *is;
    if (ch == '\r') {
        ++is;
        ch = *is;
    }

    if (ch == '\n') {
        ++is;
        return true;
    }
    
    return false;
}


bool next_section(std::input_iterator auto & is) {
    return *skip_whitespace(is) == '[';
}

using SectionKey = std::string;

bool read_section_key(std::input_iterator auto & is, SectionKey & section_key) {
    
    auto c = *is;
    if(c != '[') {
        return false;
    }
    ++is;

    for(c = *is; std::isalnum(c) || c == '_'; c = *is) {
        section_key.push_back(c);
        ++is;
    }
    if (c != ']') {
        return false;
    }
    ++is;
    return true;
}

template<typename Section>
bool parse_ini_section(std::input_iterator auto & is, Section & section) {
    
    static_assert(section.type_ == IniType::Section);

    auto key_values = destructure(section);
    
    skip_comment(is);
    while(true) {

        if(!has_next_key_value(is)) {
            return true;
        }

        auto key = Key{};
        if(!read_key(is, key)) {
            std::cout << std::format("Error on line {} column {}: Could not read key\r\n", 0, 0, key);
            return false;
        }
        
        

        bool key_found = false;
        bool key_value_ok = false;
        apply_if_else(
            key_values, 
            [&](auto const & entry) { return key == entry.key_;},
            [&](auto & entry) {

                static_assert(entry.type_ == IniType::KeyValue);
                key_found = true;

                if(!consume_key_value_seperator(is)) {
                    std::cout << std::format(
                        "Error on line {} column {}: Could not find key seperator\r\n",
                        0, 0, key
                    );
                    return;
                }

                key_value_ok = read_value(is, entry.value);
            }
        );

        if(!key_found) {
            std::cout << std::format("Error on line {} column {}: Section [{}] not found\r\n", 0, 0, key);
            return false;
        }
        if(!key_value_ok) {
            std::cout << "key_value_ok" << std::endl;
            return false;
        }

        skip_comment(is);
    }

    return true;
}

template<typename Config>
bool parse_ini(std::input_iterator auto & is, Config & config) {

    auto sections = destructure(config);

    skip_comment(is);
    while(*is != EOF && *is != '\0') {

        if (!next_section(is)) {
            return false;
        }

        auto key = SectionKey{};
        if(!read_section_key(is, key)) {
            return false;
        }
        
        bool section_found = false;
        bool section_ok = true;
        apply_if_else(
            sections, 
            [&](auto const & section) { return key == section.key_;},
            [&](auto & section) {

                section_found = true;
                section_ok = parse_ini_section(is, section);
            }
        );

        if(!section_found) {
            std::cout << std::format("Error on line {} column {}: Section [{}] not found\r\n", 0, 0, key);
            return false;
        }

        if(!section_ok) {
            return false;
        }

        skip_comment(is);
        skip_whitespace(is);
    }

    std::cout << std::format("Last: {:02x}\r\n", *is);
    return true;
}

void write(std::ostream & os, std::string_view v) {
    os.write(v.data(), v.size());
}

void write(std::ostream & os, int v) {
    os << v;
}

void write(std::ostream & os, float v) {
    os << v;
}
void write(std::ostream & os, std::string v) {
    os << '"';
    for(auto const c : v) {
        switch (c) {
            case '\\': os << "\\\\"; break;
            case  '"': os << "\\\""; break;
            case '\b': os << "\\b"; break;
            case '\f': os << "\\f"; break;
            case '\n': os << "\\n"; break; 
            case '\r': os << "\\r"; break;
            case '\t': os << "\\t"; break;
            default: os << c;
        }
    }
    os << '"';
}
template<typename KeyValue>
void compose_ini_key_value(std::ostream & os, KeyValue const & kv) {
    write(os, kv.key_);
    write(os, std::string_view{" = "});
    write(os, kv.value);
    write(os, std::string_view{"\r\n"});
}

template<typename Section>
void compose_ini_section(std::ostream & os, Section const & section) {
    write(os, std::string_view{"["});
    write(os, section.key_);
    write(os, std::string_view{"]\r\n"});

    auto key_values = destructure(section);
    std::apply([&](auto &&... s) { (compose_ini_key_value(os, s), ...);}, key_values);
    write(os, std::string_view{"\r\n"});
}

template<typename Config>
void compose_ini(std::ostream & os, Config const & config) {
    auto sections = destructure(config);
    std::apply([&](auto &&... s) { (compose_ini_section(os, s), ...);}, sections);
}


#include <iterator>

int main(int argc, char ** argv) {

    auto sss = InputStream2{};
    // auto f = std::ifstream("/home/ajinkya/src/scratchpad/cpp/test.ini");
    // auto sss = std::istreambuf_iterator<char>(f);
    auto sss = std::istreambuf_iterator<char>(std::cin);
    std::cout << (parse_ini(sss, g_config) ? "Parsed\r\n" : "Failed\r\n") << std::endl;

    compose_ini(std::cout, g_config);
}

