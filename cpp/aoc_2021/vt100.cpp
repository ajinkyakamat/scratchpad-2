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

struct IoResult;
IoResult vt100_write(std::string_view v);

enum class IoStatus {
    Done,
    Timeout,
    Error
} ;
struct IoResult {
    IoStatus status;  
    std::size_t bytes_read;

    static constexpr IoResult make_timeout() { return {IoStatus::Timeout, 0};}
    static constexpr IoResult make_done(std::size_t bytes) { return {IoStatus::Done, bytes};}
};

void print_banner() {


    constexpr static std::array<std::bitset<64>, 5> banner = {
        0b000000000000011111110110111111101100000011111100000011111001100,
        0b000000010000011000000110110000001100000011000110000110001101100,
        0b001000111000011111000110111110001100000011000110000111111101100,
        0b011101111100011000000110110000001100000011000110000110001101100,
        0b111111111110011000000110111111101111111011111100000110001101100
    };

    constexpr static std::array<char const * const, 5> text = {
        "",
        "",
        "Timing Board",
        "Version v1.2",
        ""
    };

    static auto constexpr filled = std::string_view{"█"};
    static auto constexpr gap = std::string_view{" "};

    static constexpr auto orange_color_start = std::size_t{0};
    static constexpr auto white_colot_start = std::size_t{12};
    vt100_write("\r\n\r\n");
    
    for(auto r = 0; r < 5; ++r) {
        auto const & row = banner[r];
        auto const last = row.size() - 1;
        for (auto i = 0; i <= last; ++i) {
            if(i == orange_color_start) {
                vt100_write("\033[38;5;208m");
            } else if (i == white_colot_start) {
                vt100_write("\033[0m");
            }
            vt100_write(row[last - i] ? filled : gap);
        }
        vt100_write(" ");
        vt100_write(text[r]);
        vt100_write("\r\n");
    }
    vt100_write("\r\n");        

}

#include <fcntl.h>
#include <unistd.h>

int fd = 0;
static auto state = 1;
IoResult vt100_read(void * buffer, std::size_t count) {
    auto const bytes_read = read(fd, buffer, count);
    if (bytes_read == -1) {
        return IoResult::make_timeout();
    }
    return IoResult::make_done(bytes_read);
}
    
IoResult vt100_write(char const * buffer, std::size_t count) {
    return IoResult::make_done(write(fd, buffer, count));
}

IoResult vt100_write(std::string_view v) {
    return vt100_write(v.data(), v.size());
}

#include <stdio.h>
#include <stdint.h>


template<std::size_t Capacity>
struct Line {

    bool insert(char c) noexcept {
        
        if (m_size == Capacity) {
            return false;
        }

        if (m_pos != m_size) {
            auto end = m_size == m_buffer.size() ? &m_buffer[m_size - 1] : &m_buffer[m_size];
            std::copy(&m_buffer[m_pos], end, &m_buffer[m_pos + 1]);
        }

        m_buffer[m_pos] = c;
        ++m_size;
        ++m_pos;

        return true;
    }

    void erase() noexcept {
        if (m_pos == 0) {
            return;
        }

        if (m_pos != m_size) {
            std::copy(&m_buffer[m_pos], &m_buffer[m_size], &m_buffer[m_pos - 1]);
        }
        
        --m_pos;
        --m_size;

    }

    void clear() noexcept {
        m_size = 0;
        m_pos = 0;
    }

    void move_cursor_by_word(std::int32_t n) {

        //TODO: Clean this
        if (m_size == 0) {
            return;
        }

        auto sign = n < 0 ? -1 : 1;
        auto mag = n * sign;

        for(auto i = std::size_t{0}; i < mag; ++i) {
            
            if (sign > 0) {

                if (m_pos == m_size) {
                    return;
                }

                
                for(auto use_alpha_num = std::isalnum(m_buffer[m_pos]); m_pos != m_size; ++m_pos) {
                    if (use_alpha_num ^ std::isalnum(m_buffer[m_pos])) {
                        break;
                    }
                }

            } else {
                
                if (m_pos == 0) {
                    return;
                }
                
                
                for(auto use_alpha_num = std::isalnum(m_buffer[m_pos - 1]); m_pos != 0; --m_pos) {
                    if (use_alpha_num ^ std::isalnum(m_buffer[m_pos - 1])) {
                        break;
                    }
                }

            }
            
        }

    }

    void move_cursor_relative(std::int32_t n) noexcept {
            m_pos = std::clamp(m_pos + n, std::int32_t{0}, static_cast<std::int32_t>(m_size));
    }


    void end() noexcept {
        m_pos = m_size;
    }

    void home() noexcept {
        m_pos = 0;
    }

    std::string_view view() const {
        return {m_buffer.data(), m_size};
    }

    static constexpr std::size_t capacity() {
        return Capacity;
    }

    auto cursor() const noexcept {
        return m_pos;
    }

private:

    std::size_t m_size = 0;
    std::int32_t m_pos = 0;
    std::array<char, Capacity> m_buffer;

};

class Terminal {

    enum class KeyMode {
        Normal,
        Escape
    };

    enum class Modifier : uint8_t {
        None = 0,
        Alt = 3,
        Ctrl = 5,
        Shift = 2
    };

    static constexpr char ESC = '\e';
    static constexpr char CTRL_C = '\x03';
    static constexpr char DEL = '\x7F';

    enum class AnsiControlSequenceCommand : char {
        CursorUp = 'A',
        CursorDown = 'B',
        CursorForward = 'C',
        CursorBack = 'D',
        Jump = '~'
    };

public:

    enum class SpinResult {
        BufferFull,
        CommandAvailable,
        BufferUpdated,
        Ok,
        Error
    };

    SpinResult spin_once() {

        auto const read_result = vt100_read(m_read_buffer.data(), m_read_buffer.size());
        
        if (read_result.status == IoStatus::Timeout) {
            return SpinResult::Ok;
        }

        if (read_result.status != IoStatus::Done) {
            return SpinResult::Error;
        }
        
        auto const read_view = std::string_view{cbegin(m_read_buffer), read_result.bytes_read};
        
        for(auto const c : read_view) {
        
            switch (m_mode) {
                case KeyMode::Normal: {
                    
                    if (c == ESC) {
                        m_mode = KeyMode::Escape;
                        clear_esc_buffer();
                        break;
                    } else if (c == '\n' || c == '\r') {
                        //TODO: What to do if there are bytes in the read buffer
                        auto const line_view = m_line.view();
                        auto const has_content = std::all_of(
                            cbegin(line_view), cend(line_view),
                            [](char const c) {return std::isspace(c);}
                        );
                        if(has_content){
                            reset();
                            return SpinResult::BufferUpdated;
                        } else {
                            save_to_history();
                            return SpinResult::CommandAvailable;
                        }
                    } else if (c == '\b' || c == DEL) {
                        m_line.erase();
                        break;
                    } else if (c == '\t') {
                        //TODO: Auto complete
                        break;
                    } else if (c == CTRL_C) {
                        m_line.clear();
                        clear_esc_buffer();
                        return SpinResult::BufferUpdated;
                    }

                    
                    if(!m_line.insert(c)) {
                        return SpinResult::BufferFull;
                    }
                }
                break;
                case KeyMode::Escape: {
                    
                    // TODO: Handle what happens when buffer is full
                    if(!insert_escape_sequence_buffer(c)) {
                        return SpinResult::BufferFull;
                    }

                    if(process_escape_sequence_buffer()) {
                        m_mode = KeyMode::Normal;
                        clear_esc_buffer();
                    } 

                }
                break;
            } 
        }



        return SpinResult::BufferUpdated;
    }

    std::string_view line_buffer() const {
        return m_line.view();
    }

    int32_t line_cursor() const {
        return m_line.cursor();
    }

    void reset() {
        m_line.clear();
        clear_esc_buffer();
    }
private:

    void save_to_history() {

        m_history_pos = -1; //TODO: Maybe seperate this
        
        //TODO: 
        auto end = m_history_size == m_history.size() ? &m_history[m_history_size - 1] : &m_history[m_history_size];
        m_history_size +=  m_history_size != m_history.size();
        std::copy(m_history.begin(), end, m_history.begin() + 1);
        m_history[0] = m_line;

        for(auto i = 0; i < m_history_size; ++i) {
            std::cout << std::format("H{}. {}\r\n", i, m_history[i].view());
        }
    }

    void history_move_by(std::int8_t n) {
        m_history_pos = std::clamp(
            static_cast<std::int8_t>(m_history_pos + n),
            std::int8_t{-1}, static_cast<std::int8_t>(m_history_size - 1)
        );

        if (m_history_pos == -1) {
            return;
        }

        m_line = m_history[m_history_pos];
    }

    void clear_esc_buffer() {
        m_esc_size = 0;
    }

    void erase_line_buffer() {
        
    }

    bool insert_escape_sequence_buffer(char c) {
        if (m_esc_size == m_esc_buffer.size()) {
            return false;
        }

        m_esc_buffer[m_esc_size] = c;
        ++m_esc_size;

        return true;
    }

    bool process_escape_sequence_buffer() {

        if (m_esc_size < 2) {
            return false;
        }

        if(m_esc_buffer[0] != '[') {
            // Code not supported
            return true;
        }

        auto const & command = m_esc_buffer[m_esc_size - 1];

        auto is_command = [](char c) {
            return c != ';' && !std::isdigit(c);
        };
        if (!is_command(command)) {
            return false;
        }
        
        auto const param_begin = &m_esc_buffer[1];

        auto parse_cursor_command = [&](){
            auto modifier = Modifier::None;
            auto pos = uint32_t{1};
            if (param_begin == &command) {
                return std::tuple{true, pos, modifier};
            }

            auto result = std::from_chars(param_begin, &command, pos);
            if (result.ec != std::errc{}) {
                return std::tuple{false, pos, modifier};
            }
        

            if (*result.ptr != ';') {
                return std::tuple{false, pos, modifier};
            }
            
            
            result = std::from_chars(++result.ptr, &command, *reinterpret_cast<std::uint8_t*>(&modifier));
            if (result.ec != std::errc{}) {
                return std::tuple{false, pos, modifier};
            }

            return std::tuple{true, pos, modifier};
        };

        switch (static_cast<AnsiControlSequenceCommand>(command)) {
            case AnsiControlSequenceCommand::CursorUp:{

                auto [success, n, modifier] = parse_cursor_command();
                if(!success) {
                    return true;
                }

                history_move_by(n);
                return true;
            }
            case AnsiControlSequenceCommand::CursorDown:{

                auto [success, n, modifier] = parse_cursor_command();
                if(!success) {
                    return true;
                }

                history_move_by(-n);
                return true;
            }
            case AnsiControlSequenceCommand::CursorForward:{
                
                auto [success, n, modifier] = parse_cursor_command();
                
                if(!success) {
                    return true;
                }

                if(modifier == Modifier::Alt || modifier == Modifier::Ctrl) {
                    m_line.move_cursor_by_word(n);
                } else {
                    m_line.move_cursor_relative(n);
                }
                
                return true;
            }
            case AnsiControlSequenceCommand::CursorBack:{
                auto [success, n, modifier] = parse_cursor_command();

                if(!success) {
                    return true;
                }

                if(modifier == Modifier::Alt || modifier == Modifier::Ctrl) {
                    m_line.move_cursor_by_word(-n);
                } else {
                    m_line.move_cursor_relative(-n);
                }

                return true;
            }
            case AnsiControlSequenceCommand::Jump:{
                auto n = uint32_t{};
                if (std::from_chars(param_begin, &command, n).ec != std::errc{}) {
                    return true;
                }

                if (n == 1) {
                    m_line.home();
                } else if (n == 4) {
                    m_line.end();
                } else {
                    std::cout << std::format("Unhandled jump command {} \r\n", n);
                }

                return true;
            }
            default: {
                std::cout << std::format(
                    "Unhandled control sequence \\e{} \r\n",
                    std::string_view(m_esc_buffer.data(), m_esc_size)
                );
            }
        }

        return true;

    }

    static constexpr std::size_t line_buffer_capacity = 64;
    static constexpr std::size_t read_buffer_capacity = 64;
    static constexpr std::size_t esc_buffer_capacity = 32;
    static constexpr std::size_t history_capacity = 5;

    Line<line_buffer_capacity> m_line = {};
    
    std::array<char, read_buffer_capacity> m_read_buffer;
    std::size_t m_read_buffer_size = 0;

    std::array<char, esc_buffer_capacity> m_esc_buffer;
    std::size_t m_esc_size = 0;

    std::array<Line<line_buffer_capacity>, history_capacity> m_history;
    std::int8_t m_history_pos = -1;
    std::int8_t m_history_size = 0;

    KeyMode m_mode = KeyMode::Normal;
};

int main(int argc, char ** argv) {

    fd = open("/dev/pts/5", O_RDWR | O_NONBLOCK);
    auto terminal = Terminal();

    print_banner();

    // vt100_write(banner.data(), banner.size());

    static constexpr auto prompt = std::string_view{"\x1B[2K\x1B[1G\e[32mtiming_board>\e[0m "};

    vt100_write(prompt.data(), prompt.size());
    while(true) {
        auto const result = terminal.spin_once();

        if(result == Terminal::SpinResult::CommandAvailable) {
            auto s = terminal.line_buffer();
            vt100_write("\r\n", 2);
            auto response = std::format("Processing Line {} \r\n", s);
            vt100_write(response.c_str(), response.size());
            std::cout << response;
            terminal.reset();
            vt100_write(prompt.data(), prompt.size());
        } else if(result == Terminal::SpinResult::BufferFull) {
            std::cout << "Buffer full truncating input...";
        } else if (result == Terminal::SpinResult::BufferUpdated) {
            auto response = std::format("{}{}\x1B[{}G", prompt, terminal.line_buffer(), terminal.line_cursor() + 1 + 14);
            vt100_write(response.c_str(), response.size());
        }
    }


    return EXIT_SUCCESS;
}