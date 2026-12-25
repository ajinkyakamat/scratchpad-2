#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

template<typename T, std::size_t Capacity>
struct OverSizedArray {
    std::array<T, Capacity> data;
    std::size_t size;
};

template<typename T, std::size_t Capacity, typename Container>
constexpr auto to_oversized_array(Container const & c) {
    OverSizedArray<T, Capacity> result = {};
    std::copy(c.begin(), c.end(), result.data.begin());
    result.size = c.size();
    return result;
}

consteval auto to_right_sized_array(auto callable) {

    using ReturnType = std::invoke_result_t<decltype(callable)>::value_type;

    //TODO: Find a way to not call this twice
    constexpr auto capacity = callable().size();
    constexpr auto oversized = to_oversized_array<ReturnType, capacity>(callable());
    std::array<ReturnType, capacity> result;
    std::copy(oversized.data.begin(), std::next(oversized.data.begin(), oversized.size), result.begin());
    
    return result;
}

template<auto Data>
consteval auto &make_static() {
    return Data;
}

consteval auto to_string_view(auto callable) -> std::string_view {
    constexpr auto &static_data = make_static<to_right_sized_array(callable)>();
    return std::string_view{static_data.begin(), static_data.end()};
}

consteval auto to_span(auto callable) {
    constexpr auto &static_data = make_static<to_right_sized_array(callable)>();
    return std::span{static_data.begin(), static_data.end()};
}

int main(int argc, char** argv) {

    constexpr static auto str = to_string_view([](){
        return std::string("Hello ") + std::string("World!!!");
    });

    std::cout << str << std::endl;

    constexpr static auto vec = to_span([](){
        auto vec = std::vector<int>{1, 2, 3, 4};
        vec.push_back(42);
        return vec;
    });

    for(auto const & e : vec) {
        std::cout << e << " ";
    }

    return EXIT_SUCCESS;
}