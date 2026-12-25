#include <algorithm>
#include <array>
#include <bitset>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <iostream>
#include <numeric>
#include <string_view>
#include <variant>
#include <optional>
#include <string>

#include <boost/container/static_vector.hpp>

struct ControlSequence {
    using Parameters = boost::container::static_vector<std::uint8_t, 4>;
    char command;
    Parameters parameters;
};

std::from_chars_result from_chars(char const * first, char const * last, ControlSequence & ctrl) {

    auto itr = first;

    static constexpr auto start_sequence = std::string_view("[");

    if(!std::string_view{itr, last}.starts_with(start_sequence)) {
        return {itr, std::errc::invalid_argument};
    }

    itr = std::next(itr, start_sequence.size());

    if(itr == last) {
        return {itr, std::errc::invalid_argument};
    }

    for (
        bool expect_number = std::isdigit(*itr);
        expect_number;
        expect_number = *itr == ';', itr = std::next(itr, expect_number)
    ) {

        decltype(ctrl.parameters)::value_type value;

        auto [ptr, ec] = std::from_chars(itr, last, value);
        if (ec != std::errc{} && ptr == last) {
            return {itr, std::errc::invalid_argument};
        }

        itr = ptr;

        if (ctrl.parameters.size() != ctrl.parameters.max_size()) {
            ctrl.parameters.push_back(value);
        }
    }

    if(itr == last) {
        return std::from_chars_result{itr, std::errc::invalid_argument};
    }

    ctrl.command = *itr;

    return std::from_chars_result{++itr, std::errc{}};
}



enum class Modifier : char {
    None = 0,
    Alt = 3,
    Ctrl = 5,
    Shift = 2
};

template <>
struct std::formatter<Modifier> : std::formatter<std::string_view> {
    auto format(Modifier m, format_context& ctx) const {
        auto name = std::string_view{"<Unknown>"};
        switch(m) {
            case Modifier::None: name = "None"; break;
            case Modifier::Alt: name = "Alt"; break;
            case Modifier::Ctrl: name = "Ctrl"; break;
            case Modifier::Shift: name = "Shift"; break;            
        }
        return std::formatter<std::string_view>::format(name, ctx);
    }
};

template<auto... DefaultValues>
auto from_parameters_or(ControlSequence::Parameters const & p) {
    auto has_more = p.size() > sizeof...(DefaultValues);
    return [&]<std::size_t... Is>(std::index_sequence<Is...>){
        return std::tuple{
            p.size() > Is ? static_cast<decltype(DefaultValues)>(p[Is]) : DefaultValues ..., has_more
        };
    }(std::make_index_sequence<sizeof...(DefaultValues)>{});
}

void move_cursor(int direction, ControlSequence::Parameters const & p) {

    auto [n, modifier, has_more] = from_parameters_or<1, Modifier::None>(p);
    std::cout << std::format("Cursor: {}, {}\r\n", n * direction, modifier);
}

void move_history(int direction, ControlSequence::Parameters const & p) {

    auto [n, modifier, has_more] = from_parameters_or<1, Modifier::None>(p);
    std::cout << std::format("History: {}, {}\r\n", n * direction, modifier);

}

void jump(ControlSequence::Parameters const & p) {
    auto [n, has_more] = from_parameters_or<0>(p);
    if (n == 1) {
        std::cout << std::format("Jump home\r\n");
    } else if (n == 4) {
        std::cout << std::format("Jump end\r\n");
    } else {
        std::cout << std::format("Unhandled jump command {} \r\n", n);
    }
}

struct EscapeMode {

    boost::container::static_vector<char, 10> buffer = {};

    void process_character(char c) {

    }

    bool process_esc_buffer() {
    
        auto const first  = buffer.data();
        auto const last = std::next(buffer.data(), buffer.size());

        auto ctrl = ControlSequence{};

        auto [ptr, ec] = from_chars(first, last, ctrl);
        if (ec != std::errc{}) {
            return false;
        }

        switch (ctrl.command) {
            case 'A': move_cursor(-1, ctrl.parameters); break;
            case 'B': move_cursor(1, ctrl.parameters); break;
            case 'C': move_history(1, ctrl.parameters); break;
            case 'D': move_history(-1, ctrl.parameters); break;
            case '~': jump(ctrl.parameters); break;
        }

        return true;
    }
};

struct NormalMode {
    boost::container::static_vector<char, 10> line{};
};

enum class ErrorMode {
    EscapeBufferFull,
    CharacterBufferFull,
};

using Mode = std::variant<NormalMode, EscapeMode, ErrorMode>;

template<class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };

bool spin_once() {

    auto mode = Mode{};

    auto normal_mode = NormalMode{};
    auto escape_mode = std::optional<EscapeMode>{};

    for(auto const c : std::string_view{"\e[4;4~ABCvfdbsdbfdbf\nEFG\n"}) {

        if(escape_mode.has_value()) {

            auto & e = escape_mode.value();
            if(e.buffer.size() == e.buffer.max_size()) {
                std::cout << "Error Escape Buffer Full" << std::endl;
                return false;
            }

            e.buffer.push_back(c);
            if(e.process_esc_buffer()) {
                escape_mode = std::nullopt;
                continue;
            } else {
                continue;
            }
        }

        if (c == '\e') {
            escape_mode = EscapeMode{};
            continue;
        } else if (c == '\n') {
            auto line_view = std::string_view{normal_mode.line.data(), normal_mode.line.size()};
            std::cout << std::format("Processing {}\r\n", line_view);
            normal_mode = NormalMode{};
            continue;
        } else {
            if (normal_mode.line.size() != normal_mode.line.max_size()) {
                normal_mode.line.push_back(c);
            } else {
                std::cout << "Buffer full\r\n";
            }
        }

                

                
    }

    return false;
}


int main(int argc, char ** argv) {

    spin_once();

    // esc_buffer.push_back('\e');
    // esc_buffer.push_back('[');
    // esc_buffer.push_back('4');
    // esc_buffer.push_back(';');
    // esc_buffer.push_back('3');
    // esc_buffer.push_back('~');

    // process_esc_buffer();

    return EXIT_SUCCESS;
}
