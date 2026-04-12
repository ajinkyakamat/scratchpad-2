#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <iostream>
#include <string_view>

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

static auto state = 1;
IoResult vt100_read(void * buffer, std::size_t count) {

    auto str = std::string_view{};

    switch(state) {
        case 1: str = "\bcom\x1B"; break;
        case 2: str = "[4Dmand1\b\r\n"; break;
        default: exit(0);
    }

    

    if (count < str.size()) {
        return IoResult::make_timeout();
    }
    memcpy(buffer, str.data(), str.size());
 
    return IoResult::make_done(str.size());
}
    
IoResult vt100_write(void * buffer, std::size_t count) {
    return IoResult::make_done(count);
}


class Terminal {

    enum class Mode {
        Normal,
        Escape
    };

    static constexpr char ESC = '\x1B';
    static constexpr char CTRL_C = '\x03';

    enum class AnsiControlSequenceCommand : char {
        CursorUp = 'A',
        CursorDown = 'B',
        CursorForward = 'C',
        CursorBack = 'D',
    };

public:

    enum class SpinResult {
        BufferFull,
        CommandAvailable,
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
                case Mode::Normal: {
                    
                    if (c == ESC) {
                        m_mode = Mode::Escape;
                        clear_esc_buffer();
                        break;
                    } else if (c == '\r') {
                        // Ignore '\r'
                        break;
                    } else if (c == '\n') {
                        //TODO: What to do if there are bytes in the read buffer
                        return SpinResult::CommandAvailable;
                    } else if (c == '\b') {
                        erase_line_buffer();
                        break;
                    } else if (c == '\t') {
                        //TODO: Auto complete
                        break;
                    } else if (c == CTRL_C) {
                        clear_line_buffer();
                        clear_esc_buffer();
                        return SpinResult::Ok;
                    }

                    if(!insert_line_buffer(c)) {
                        return SpinResult::BufferFull;
                    }
                }
                break;
                case Mode::Escape: {
                    
                    // TODO: Handle what happens when buffer is full
                    if(!insert_escape_sequence_buffer(c)) {
                        return SpinResult::BufferFull;
                    }

                    if(process_escape_sequence_buffer()) {
                        m_mode = Mode::Normal;
                        clear_esc_buffer();
                    } 

                }
                break;
            } 
        }



        return SpinResult::Ok;
    }

    std::string_view line_buffer() const {
        return std::string_view{cbegin(m_line_buffer), m_line_size};
    }

    void clear_line_buffer() {
        m_line_pos = 0;
        m_line_size = 0;

    }

private:

    void clear_esc_buffer() {
        m_esc_size = 0;
    }

    void erase_line_buffer() {
        if (m_line_pos == 0) {
            return;
        }

        if (m_line_pos != m_line_size) {
            std::copy(&m_line_buffer[m_line_pos], &m_line_buffer[m_line_size], &m_line_buffer[m_line_pos - 1]);
        }
        
        --m_line_pos;
        --m_line_size;

        return;

    }

    bool insert_line_buffer(char c) {

        if (m_line_size == m_line_buffer.size()) {
            return false;
        }

        if (m_line_pos == m_line_size) {
            m_line_buffer[m_line_pos] = c;
        } else {
            std::copy(&m_line_buffer[m_line_pos], &m_line_buffer[m_line_size], &m_line_buffer[m_line_pos + 1]);
            m_line_buffer[m_line_pos] = c;
        }
        
        ++m_line_pos;
        ++m_line_size;

        return true;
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
        if (m_esc_buffer[0] == '[' && !std::isalpha(command)) {
            return false;
        }
        
        switch (static_cast<AnsiControlSequenceCommand>(command)) {
            case AnsiControlSequenceCommand::CursorUp:{
                auto n = m_line_pos;
                auto conv_result = std::from_chars(&m_esc_buffer[1], &command, n);
                if (conv_result.ec != std::errc{} || conv_result.ptr != &command) {
                    return true;
                }
                std::cout << std::format("Cursor Up by [{}]\r\n", n);
                return true;
            }
            case AnsiControlSequenceCommand::CursorDown:{
                auto n = m_line_pos;
                auto conv_result = std::from_chars(&m_esc_buffer[1], &command, n);
                if (conv_result.ec != std::errc{} || conv_result.ptr != &command) {
                    return true;
                }
                std::cout << std::format("Cursor Down by [{}]\r\n", n);
                return true;
            }
            case AnsiControlSequenceCommand::CursorForward:{
                auto n = m_line_pos;
                auto conv_result = std::from_chars(&m_esc_buffer[1], &command, n);
                if (conv_result.ec != std::errc{} || conv_result.ptr != &command) {
                    return true;
                }
                std::cout << std::format("Cursor Forward by [{}]\r\n", n);
                auto const new_position = m_line_pos + n;
                if(new_position < m_line_size) {
                    m_line_pos = new_position;
                } else {
                    m_line_pos = m_line_size;
                }

                return true;
            }
            case AnsiControlSequenceCommand::CursorBack:{
                auto n = m_line_pos;
                auto conv_result = std::from_chars(&m_esc_buffer[1], &command, n);
                if (conv_result.ec != std::errc{} || conv_result.ptr != &command) {
                    return true;
                }
                std::cout << std::format("Cursor Back by [{}]\r\n", n);

                auto const new_position = m_line_pos - n;
                if(new_position > 0) {
                    m_line_pos = new_position;
                } else {
                    m_line_pos = 0;
                }

                return true;
            }
        }

        return true;

    }

    static constexpr std::size_t line_buffer_capacity = 64;
    static constexpr std::size_t read_buffer_capacity = 64;
    static constexpr std::size_t esc_buffer_capacity = 32;

    std::array<char, line_buffer_capacity> m_line_buffer;
    std::size_t m_line_size = 0;
    std::int32_t m_line_pos = 0;

    std::array<char, read_buffer_capacity> m_read_buffer;
    std::size_t m_read_buffer_size = 0;

    std::array<char, esc_buffer_capacity> m_esc_buffer;
    std::size_t m_esc_size = 0;

    Mode m_mode = Mode::Normal;
};

int main(int argc, char ** argv) {

    auto terminal = Terminal();


    while(true) {
        auto const result = terminal.spin_once();

        if(result == Terminal::SpinResult::CommandAvailable) {
            std::cout << std::format("Processing Line {} \r\n", terminal.line_buffer());
        } else if(result == Terminal::SpinResult::BufferFull) {
            std::cout << "Buffer full truncating input...";
        } 
        ++state;
    }


    return EXIT_SUCCESS;
}