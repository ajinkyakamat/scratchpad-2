#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <iostream>
#include <iterator>

#include <concepts>
#include <functional>
#include <iterator>
#include <utility>

std::string m_data;

class function_output_iterator
{
public:
    using iterator_concept  = std::output_iterator_tag;
    using iterator_category = std::output_iterator_tag;
    using difference_type   = std::ptrdiff_t;

    function_output_iterator() = default;

    // Dereference
    function_output_iterator& operator*() noexcept {
        return *this;
    }

    // Pre-increment
    function_output_iterator& operator++() noexcept {
        return *this;
    }

    // Post-increment
    function_output_iterator operator++(int) noexcept {
        return *this;
    }

    function_output_iterator& operator=(char c) {
        m_data.push_back(c);
        return *this;
    }
    
};

enum class LogLevel {
    Info, Warn, Error, Fatal
};


template <typename... Args>
void log(std::format_string<Args...> format, Args&&... args) {

    auto uart_out = function_output_iterator();

    std::format_to(uart_out, format, std::forward<Args>(args)...);

    uart_out.print();
}


int main(int argc, char const *argv[]) {
    log("Hello World!!! {}\r\n", 1);
    return EXIT_SUCCESS;
}
