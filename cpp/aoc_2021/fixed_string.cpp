#include "include/fixed_string.hpp"

#include <charconv>
#include <iostream>
#include <optional>
#include <type_traits>

#include <charconv>
#include <limits>
#include <system_error>
#include <type_traits>


template<typename Number>
struct from_chars_result {
    std::size_t ptr;
    std::errc ec;
    Number x;
};

template <typename UInt>
requires (std::is_integral_v<UInt> && !std::is_signed_v<UInt>)
constexpr from_chars_result<UInt> my_from_chars(
    const char* first,
    const char* last
) {

    UInt value;
    static_assert(std::is_unsigned_v<UInt>);

    const char* p = first;
    UInt tmp = 0;
    bool saw_digit = false;

    constexpr UInt max = std::numeric_limits<UInt>::max();

    for (; p != last; ++p) {
        char c = *p;
        if (c < '0' || c > '9') {
            break;
        }

        saw_digit = true;
        UInt digit = static_cast<UInt>(c - '0');

        // Check whether tmp * 10 + digit would overflow before doing it.
        if (tmp > max / 10 || (tmp == max / 10 && digit > max % 10)) {
            return {0, std::errc::result_out_of_range};
        }

        tmp = static_cast<UInt>(tmp * 10 + digit);
    }

    if (!saw_digit) {
        return {0, std::errc::invalid_argument};
    }

    value = tmp;
    return {static_cast<std::size_t>(std::distance(p, first)), std::errc{}, value};
}

template <typename Int>
requires (std::is_integral_v<Int> && std::is_signed_v<Int>)
constexpr from_chars_result<Int> my_from_chars(
    const char* first,
    const char* last
) {

    Int value;

    if (first == last) {
        return {0, std::errc::invalid_argument};
    }

    const char* p = first;
    bool negative = false;

    if (*p == '-') {
        negative = true;
        ++p;
    } else if (*p == '+') {
        ++p;
    }

    if (p == last || *p < '0' || *p > '9') {
        return {0, std::errc::invalid_argument};
    }

    using UInt = std::make_unsigned_t<Int>;
    UInt tmp = 0;

    constexpr UInt pos_limit =
        static_cast<UInt>(std::numeric_limits<Int>::max());

    constexpr UInt neg_limit =
        static_cast<UInt>(-(std::numeric_limits<Int>::min() + 1)) + 1;
    // For int32_t this is 2147483648

    const UInt limit = negative ? neg_limit : pos_limit;

    const char* digit_start = p;

    for (; p != last; ++p) {
        char c = *p;
        if (c < '0' || c > '9') {
            break;
        }

        UInt digit = static_cast<UInt>(c - '0');

        if (tmp > limit / 10 || (tmp == limit / 10 && digit > limit % 10)) {
            return {0, std::errc::result_out_of_range};
        }

        tmp = static_cast<UInt>(tmp * 10 + digit);
    }

    if (p == digit_start) {
        return {0, std::errc::invalid_argument};
    }

    if (negative) {
        if (tmp == neg_limit) {
            value = std::numeric_limits<Int>::min();
        } else {
            value = static_cast<Int>(-static_cast<Int>(tmp));
        }
    } else {
        value = static_cast<Int>(tmp);
    }

    return {static_cast<std::size_t>(std::distance(p, first)), std::errc{}, value};
}

int main() {
    {
        auto constexpr s = "456";
        int x = 123;
        auto constexpr r = my_from_chars<uint16_t>(s, s + 3);
        std::cout << r.x << " " << (r.ec == std::errc{}) << "\n";
    }

    {
        auto constexpr s = "99999999999";
        int x = 123;
        auto constexpr r = my_from_chars<int>(s, s + 12);
        std::cout << r.x << " "
                  << (r.ec == std::errc::result_out_of_range) << "\n";
    }

    {
        auto constexpr s = "abc";
        int x = 123;
        auto constexpr r = my_from_chars<int>(s, s + 3);
        std::cout << r.x << " "
                  << (r.ec == std::errc::invalid_argument) << "\n";
    }

    {
        auto s = "2147483647";
        int x = 0;
        auto r = my_from_chars<int>(s, s + 11);
        std::cout << r.x << " " << (r.ec == std::errc{}) << "\n";
    }
}