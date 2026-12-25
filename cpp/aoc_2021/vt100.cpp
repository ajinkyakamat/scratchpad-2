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
#include <ranges>
#include <cmath>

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
#include <boost/container/static_vector.hpp>
#include <vector>

template<std::size_t Capacity>
struct Line {

    using Buffer = std::vector<char>;

    bool insert(char c) noexcept {
        
        if(m_buffer.size() == Capacity) {
            return false;
        }

        m_pos = std::next(m_buffer.insert(m_pos, c));

        return true;
    }

    void erase() noexcept {
        m_pos = m_buffer.erase(std::prev(m_pos));

    }

    void clear() noexcept {
        m_buffer.clear();
        m_pos = m_buffer.begin();
    }

    void move_cursor_by_word(std::int32_t const n) noexcept {

        for(auto i : std::ranges::iota_view{0, std::abs(n)}) {

            if(n > 0) {

                auto const begin = m_pos;
                auto const end = m_buffer.end();

                if (begin == end) {
                    return;
                }

                auto const itr = std::adjacent_find(
                    std::next(begin), end, [](auto const left, auto const right){
                    return !std::isalnum(left) && std::isalnum(right);
                });


                m_pos = itr + (itr != end);

            } else {
                
                auto const begin = typename Buffer::reverse_iterator{m_pos};
                auto const end = m_buffer.rend();

                if (begin == end) {
                    return;
                }

                auto const itr = std::adjacent_find(
                    std::next(begin), end, [](auto const left, auto const right){
                    return std::isalnum(left) && !std::isalnum(right);
                });


                m_pos = (itr + (itr != end)).base();
            }
        }
    }

    void move_cursor_relative(std::int32_t const n) noexcept {
        auto const new_pos = std::clamp(
            static_cast<std::int32_t>(cursor() + n),
            std::int32_t{0}, static_cast<std::int32_t>(m_buffer.size())
        );

        m_pos = std::next(m_buffer.begin(), new_pos);
    }


    void move_cursor_to_end() noexcept {
        m_pos = m_buffer.end();
    }

    void move_cursor_to_home() noexcept {
        m_pos = m_buffer.begin();
    }

    std::string_view view() const {
        return {m_buffer.data(), m_buffer.size()};
    }

    static constexpr std::size_t capacity() {
        return Capacity;
    }

    auto cursor() const noexcept {
        return std::distance(m_buffer.cbegin(), typename Buffer::const_iterator{m_pos});
    }

private:

    Buffer m_buffer;
    Buffer::iterator m_pos = m_buffer.begin();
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
                    m_line.move_cursor_to_home();
                } else if (n == 4) {
                    m_line.move_cursor_to_end();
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

#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>

// Telnet Command Bytes
#define IAC   255  // 0xFF
#define WILL  251  // 0xFB
#define WONT  252  // 0xFC
#define DO    253  // 0xFD
#define DONT  254  // 0xFE

// Telnet Option Codes
#define ECHO  1    // 0x01
#define GA    3    // 0x03 (Go Ahead)

void negotiate_telnet_options(int sockfd) {
    // IAC WILL GA (255, 251, 3)
    // Means: "I am willing to send the Go Ahead signal."
    unsigned char will_ga[] = {IAC, WILL, GA};
    
    // IAC WILL ECHO (255, 251, 1)
    // Means: "I will echo the characters you send back to you."
    unsigned char will_echo[] = {IAC, WILL, ECHO};

    // Sending the commands
    if (write(sockfd, will_ga, sizeof(will_ga)) < 0) {
        perror("Failed to send WILL GA");
    }
    
    if (write(sockfd, will_echo, sizeof(will_echo)) < 0) {
        perror("Failed to send WILL ECHO");
    }
}

int main(int argc, char ** argv) {

    // const char* HOST = "127.0.0.1";
    // int PORT = 8082;

    // int server_fd, client_socket;
    // struct sockaddr_in address;
    // int addrlen = sizeof(address);

    // // Create socket
    // server_fd = socket(AF_INET, SOCK_STREAM, 0);
    // if (server_fd == 0) {
    //     perror("Socket failed");
    //     return 1;
    // }

    // // Set address structure
    // address.sin_family = AF_INET;
    // address.sin_port = htons(PORT);

    // // Convert IP address
    // inet_pton(AF_INET, HOST, &address.sin_addr);

    // // Bind
    // if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
    //     perror("Bind failed");
    //     return 1;
    // }

    // // Listen
    // if (listen(server_fd, 1) < 0) {
    //     perror("Listen failed");
    //     return 1;
    // }

    // std::cout << "Server is listening..." << std::endl;

    // // Accept connection
    // client_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
    // if (client_socket < 0) {
    //     perror("Accept failed");
    //     return 1;
    // }
    
    // negotiate_telnet_options(client_socket);
    // fd = client_socket;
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
            if(s == "exit") {
                // close(client_socket);
                // close(server_fd);
                exit(0);
            }
            vt100_write("\r\n", 2);
            auto response = std::format("Processing Line {} \r\n", s);
            vt100_write(response.c_str(), response.size());
            std::cout << response;
            terminal.reset();
            vt100_write(prompt.data(), prompt.size());
        } else if(result == Terminal::SpinResult::BufferFull) {
            std::cout << "Buffer full truncating input...";
        } else if (result == Terminal::SpinResult::BufferUpdated) {
            vt100_write(prompt.data(), prompt.size());
            auto response = std::format("{}\x1B[{}G", terminal.line_buffer(), terminal.line_cursor() + 1 + 14);
            vt100_write(response.c_str(), response.size());
        }
    }


    return EXIT_SUCCESS;
}