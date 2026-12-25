#include <cstddef>
#include <cstdint>
#include <tuple>
#include <utility>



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
    // if constexpr(!std::is_aggregate_v<Type>) {
    //     static_assert(false, "Only aggregate types a can be converted to tuple");
    //     return 0;
    // } else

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
