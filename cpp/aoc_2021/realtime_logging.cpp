#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <iostream>
#include <iterator>
#include <new>
#include <source_location>
#include <type_traits>
#include <vector>

template<typename Enum>
auto to_underlying(Enum e) {
    return static_cast<std::underlying_type_t<Enum>>(e);
}

template<std::size_t N>
class CircularBuffer {
public:

    template<typename... Ts>
    bool push(Ts const &... ts) {

        auto constexpr size = (sizeof(Ts) + ...);

        if (size > bytes_available()) {
            return false;
        }

        auto push_individual = [&](auto const & t){
            std::memcpy(m_data + m_front, &t, sizeof(t));
            m_front += sizeof(t);
        };

        (push_individual(ts),...);

        return true;
    }

    template<typename... Ts>
    void pop(Ts &... ts) {

        auto pop_individual = [&](auto & t){
            std::memcpy(m_data + m_back, &t, sizeof(t));
            m_back += sizeof(t);
        };

        (pop_individual(ts),...);
    }

    std::size_t bytes_available() const noexcept {
        return N;
    }

private:  

    std::byte m_data[N];
    std::size_t m_front;
    std::size_t m_back;
};


auto g_buffer = std::array<std::byte, 150>{};
auto g_buffer_tail = std::size_t{0};
auto g_buffer_head = std::size_t{0};
auto g_buffer_full = false;
auto output = std::vector<char>{};
auto g_out_iterator = std::back_inserter(output);
std::size_t buffer_remaining() {
    return g_buffer.size() - (g_buffer_head - g_buffer_tail);
}

std::byte* buffer_data() {
    return g_buffer.data() + g_buffer_head;
}

template<typename T>
void execute(std::byte * source, void* callback()) {
    alignas(T) std::byte buffer[sizeof(T)];
    T* t = std::launder(reinterpret_cast<T *>(buffer));
}


template<typename T>
class ContainerErasedBackInserterIterator {
public:

    using iterator_category = std::forward_iterator_tag;
    using value_type        = T;
    using difference_type   = std::ptrdiff_t;
    using pointer           = T*;
    using reference         = T&;

    class Interface {
    public:

        virtual constexpr void push_back(T const & ) = 0;
        virtual constexpr void push_back(T && ) = 0;
    };

    ContainerErasedBackInserterIterator(Interface & inserter) : m_inserter(&inserter) {}

    constexpr ContainerErasedBackInserterIterator& operator=(const T& value) {
        m_inserter->push_back(value);
        return *this;
    }

    constexpr ContainerErasedBackInserterIterator& operator=(T&& value) {
        m_inserter->push_back(std::move(value));
        return *this;
    }

    constexpr ContainerErasedBackInserterIterator& operator*(){ return *this; }
    constexpr ContainerErasedBackInserterIterator& operator++(){ return *this; }
    constexpr ContainerErasedBackInserterIterator& operator++(int){ return *this; }

private:

    Interface * m_inserter;

};


class BackInserterCout : public  ContainerErasedBackInserterIterator<char>::Interface {
public:

    void push_back(char const & c) override {
        std::cout << c;
    };

    void push_back(char && c) override {
        std::cout << c;
    };

};


template<typename T>
std::size_t print(ContainerErasedBackInserterIterator<char> out_iterator, std::string_view format_spec, std::byte const * const data) {
    
    T t;
    memcpy(&t, data, sizeof(T));

    std::vformat_to(out_iterator, format_spec, std::make_format_args(t));

    return sizeof(T);
}

std::size_t print_c_str(ContainerErasedBackInserterIterator<char> out_iterator, std::string_view, std::byte const * data) {

    auto * str = reinterpret_cast<char const *>(data);
    auto i = std::size_t{0};
    for(;str[i] != '\0'; ++i) {
        *out_iterator = str[i];
    }

    return i + 1;
}

std::size_t print_c_literal(ContainerErasedBackInserterIterator<char> out_iterator, std::string_view, std::byte const * data) {

    char const * str;
    memcpy(&str, data, sizeof(str)); 

    std::size_t size;
    memcpy(&size, data + sizeof(char*), sizeof(size));
    
    for(auto i = std::size_t{}; i < size; ++i) {
        *out_iterator = str[i];
    }
    return sizeof(char *) + sizeof(std::size_t);
}

using PrintFunction = std::size_t (*)(ContainerErasedBackInserterIterator<char>, std::string_view format_spec, std::byte const *);

enum class LogLevel : uint8_t {
    Emergency = 0,
    Alert = 1,
    Critical = 2,
    Error = 3,
    Warning = 4,
    Notice = 5,
    Informational = 6,
    Debug = 7
};

std::string_view to_string_view(LogLevel level) {
    switch (level) {
        case LogLevel::Emergency: return "EMERGENCY";
        case LogLevel::Alert: return "ALERT";
        case LogLevel::Critical: return "CRITICAL";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Warning: return "WARNING";
        case LogLevel::Notice: return "NOTICE";
        case LogLevel::Informational: return "INFO";
        case LogLevel::Debug: return "DEBUG";
    }

    return "<unknown>";
}

template <>
struct std::formatter<LogLevel> : std::formatter<std::string_view> {
    auto format(LogLevel level, std::format_context& ctx) const {
        return std::formatter<std::string_view>::format(to_string_view(level), ctx);
    }
};

auto g_log_level = LogLevel::Informational;

template <typename T>
struct char_array_traits {
    static constexpr bool is_char_array = false;
};

// Specialization for const character arrays of any size N
template <std::size_t N>
struct char_array_traits<char[N]> {
    static constexpr bool is_char_array = true;
    static constexpr std::size_t size = N;
};


template <typename T>
constexpr bool is_char_array_v = char_array_traits<T>::is_char_array;

template <typename T>
constexpr std::size_t char_array_size_v = char_array_traits<T>::size;

template<typename... Args>
void log(
    std::chrono::utc_clock::time_point time, LogLevel level, std::source_location source_location,
    std::string_view fmt, Args const &... arg
) {

    if (level > g_log_level) {
        return;
    }
    
    auto buffer_write = [&](auto const & data){
        
        auto constexpr size = sizeof(data); //NOLINT(bugprone-sizeof-expression)
        if (size > buffer_remaining()) {
            return false;
        }

        std::memcpy(buffer_data(), reinterpret_cast<void const *>(&data), size);
        g_buffer_head += size;

        return true;
    };

    auto * components_written = reinterpret_cast<uint8_t*>(buffer_data());

    //TODO: Optimization char const [N] literals can be stored as just a pointer
    auto copy_args_to_buffer = [&]<typename T>(T const & data){

        if constexpr (std::is_same_v<T, char const *>) {
            auto print_function = static_cast<PrintFunction>(&print_c_str);

            if(sizeof(data) + 1 > buffer_remaining()) {
                return false;
            }
            buffer_write(print_function);

            for(auto i = std::size_t{0}; buffer_remaining() > 1 && data[i] != '\0'; ++i) {
                buffer_write(data[i]);
            }

            buffer_write('\0');

            *components_written += 1;
            return true;
        } else if constexpr (is_char_array_v<T>) {
            auto print_function = static_cast<PrintFunction>(&print_c_literal);

            if (sizeof(char*) + sizeof(std::size_t) + sizeof(print_function) > buffer_remaining()) {
                return false;
            }

            buffer_write(print_function);
            buffer_write(&data);
            buffer_write(char_array_size_v<T>);
            
            ++(*components_written);
            return true;
        } else {
            //We never accept pointers because we do not know if the original type was a pointer or a c-style array
            static_assert(!std::is_pointer<T>(), "All arguments must not be a pointer");
            static_assert(std::is_trivially_copyable<T>(), "All arguments must be triviallable copyable");

            auto print_function = static_cast<PrintFunction>(&print<T>);

            if (sizeof(data) + sizeof(print_function) > buffer_remaining()) {
                return false;
            }

            buffer_write(print_function);
            buffer_write(data);
            
            ++(*components_written);
            return true;
        }

    };

    // Mutex Grab
    
    if(!buffer_write(std::uint8_t{0})) {
        return;
    }
    ++(*components_written);

    if(!buffer_write(fmt)){
        g_buffer_full = true;
        return;
    }
    ++(*components_written);

    if(!buffer_write(time)){
        g_buffer_full = true;
        return;
    }
    ++(*components_written);

    if(!buffer_write(source_location.file_name())){
        g_buffer_full = true;
        return;
    }
    ++(*components_written);

    if(!buffer_write(source_location.line())){
        g_buffer_full = true;
        return;
    }
    ++(*components_written);

    if(!buffer_write(level)){
        g_buffer_full = true;
        return;
    }
    ++(*components_written);

    if(!(copy_args_to_buffer(arg) && ...)) {
        g_buffer_full = true;
    }

    // Mutex Release
}

template<typename... Args>
struct debug {
    debug(
        std::format_string<Args...> fmt, Args const &... arg,
        std::source_location const location = std::source_location::current()
    ){
        log(std::chrono::utc_clock::now(), LogLevel::Debug, location, fmt, arg...);
    }

};
template <typename... Args>
debug(std::format_string<Args...>, Args&&...) -> debug<Args...>;

template<typename... Args>
struct info {
    info(
        std::format_string<Args...> fmt, Args const &... arg,
        std::source_location const location = std::source_location::current()
    ){
        log(std::chrono::utc_clock::now(), LogLevel::Informational, location, fmt.get(), arg...);
    }

};
template <typename... Args>
info(std::format_string<Args...>, Args&&...) -> info<Args...>;

template<typename T>
T buffer_read() {
    T t;
    std::memcpy(&t, g_buffer.data() + g_buffer_tail, sizeof(T));
    g_buffer_tail += sizeof(T);
    return t;    
}

template<typename T>
void buffer_read_as(T & t) {
    std::memcpy(&t, g_buffer.data() + g_buffer_tail, sizeof(T));
    g_buffer_tail += sizeof(T);    
}

void flush(ContainerErasedBackInserterIterator<char> out_iterator) {

    while (g_buffer_tail != g_buffer_head) {

        auto components_remaining = buffer_read<uint8_t>() - 1;

        std::string_view format;
        if(!components_remaining) { 
            continue;
        } 
        buffer_read_as(format);
        components_remaining--;

        std::chrono::utc_clock::time_point time;
        if(!components_remaining) { 
            continue;
        } 
        buffer_read_as(time);
        components_remaining--;

        char const * file;
        if(!components_remaining) { 
            continue;
        } 
        buffer_read_as(file);
        components_remaining--;

        std::uint_least32_t line;
        if(!components_remaining) { 
            continue;
        } 
        buffer_read_as(line);
        components_remaining--;

        LogLevel level;
        if(!components_remaining) { 
            continue;
        } 
        buffer_read_as(level);
        components_remaining--;

        std::format_to(out_iterator, "[{}][{}] {}:{}: ", time, level, file, line);

        // We don't need to check for malformed format string as it is checked at
        // compile time
        for(auto i = std::size_t{0}; i != format.size();++i) {
            if (format[i] == '{') {
                if(format[i+1] == '{') {
                    *out_iterator = '{';
                } else {
                    auto const format_start = i;
                    auto const format_end = format.find('}', i);
                    auto format_spec = format.substr(format_start, format_end - format_start + 1);
                    i = format_end;

                    if(!components_remaining) {
                        std::vformat_to(out_iterator, "...[truncated]", std::make_format_args());
                        break;
                    }
                    --components_remaining;
                    auto print_function = buffer_read<PrintFunction>();
                    g_buffer_tail += print_function(out_iterator, format_spec, g_buffer.data() + g_buffer_tail);
                }
            } else if (format[i] == '}') {
                *out_iterator = '}';
                ++i;
            } else {
                *out_iterator = format[i];
            }
        }

        *out_iterator = '\n';
    }

}

struct Lifetime {
    Lifetime() {
        std::cout << "Lifetime()" << std::endl;
    }

    Lifetime(Lifetime&&) {
        std::cout << "Lifetime(&&)" << std::endl;
    }

    Lifetime(Lifetime const &) {
        std::cout << "Lifetime(Lifetime const &)" << std::endl;
    }

    Lifetime& operator=(Lifetime&&) {
        std::cout << "Lifetime& operator=(Lifetime&&)" << std::endl;
        return *this;
    }

    Lifetime& operator=(Lifetime const &) {
        std::cout << "Lifetime& operator=(Lifetime const &)" << std::endl;
        return *this;
    }

    ~Lifetime() {
        std::cout << "~Lifetime()" << std::endl;
    }
};



int main(int argc, char** argv) {

    {
        auto s = std::string("123456789ABCDEFGHIJKLMNOPQRST");
        info("hello world {} {}", "LogLevel::Critical", s.c_str());
    }

    auto cout_inserter = BackInserterCout{};
    flush(cout_inserter);
    for(auto c : output) {
        std::cout << c;
    }

    return EXIT_SUCCESS;
}