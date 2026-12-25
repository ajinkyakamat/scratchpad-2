#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <iostream>
#include <numeric>
#include <optional>
#include <sstream>
#include <string_view>
#include <tuple>
#include <utility>
#include <type_traits>
#include <vector>
#include <variant>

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


struct OversizedArray {
    std::array<char, 10*1024*1024> data{};
    std::size_t size{};
};  

constexpr auto to_oversized_array(const std::string & s) {
    OversizedArray oversized;
    std::copy(cbegin(s), cend(s), begin(oversized.data));
    oversized.size = s.size();
    return oversized;
}

consteval auto to_array(auto callable){
    auto constexpr oversized = to_oversized_array(callable());
    std::array<char, oversized.size> result;
    std::copy(oversized.data.begin(), std::next(oversized.data.begin(), oversized.size), result.begin());
    return result;
}

template<auto Data>
consteval auto &make_static() {
    return Data;
}

consteval auto to_string_view(auto callable) -> std::string_view {
    constexpr auto & data = make_static<to_array(callable)>();
    return std::string_view{data.begin(), data.size()};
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

template<typename T>
struct MemberType;

template<>
struct MemberType <bool> {
    static void print(){ std::cout << "b";}
};

template<>
struct MemberType <uint8_t> {
    static void print(){ std::cout << "u8";}
};

template<>
struct MemberType <uint16_t> {
    static void print(){ std::cout << "u16";}
};

template<>
struct MemberType <float> {
    static void print(){ std::cout << "f32";}
};

template<>
struct MemberType <double> {
    static void print(){ std::cout << "f64";}
};

template<>
struct MemberType <std::string> {
    static void print(){ std::cout << "s";}
};

template<typename T, size_t Num>
struct MemberType <std::array<T, Num>> {
    static void print(){ std::cout << 'a' << 10 ; MemberType<std::remove_cvref_t<T>>::print();}
};

template<typename T>
struct MemberType <std::vector<T>> {
    static void print(){ std::cout << 'v' << 10 ; MemberType<std::remove_cvref_t<T>>::print();}
};

// Primary template: inherits from false_type by default
template <typename T>
struct is_std_array : std::false_type {};

// Partial specialization for std::array
template <typename T, std::size_t N>
struct is_std_array<std::array<T, N>> : std::true_type {};

// Optional: C++17 helper variable template
template <typename T>
inline constexpr bool is_std_array_v = is_std_array<T>::value;

// Primary template: inherits from false_type by default
template <typename T>
struct is_std_vector : std::false_type {};

// Partial specialization for std::array
template <typename T, typename Allcator>
struct is_std_vector<std::vector<T, Allcator>> : std::true_type {};

// Optional: C++17 helper variable template
template <typename T>
inline constexpr bool is_std_vector_v = is_std_vector<T>::value;

constexpr std::string to_string(size_t num) {
    
    std::string result;
    for (;num; num = num / 10) {
        result.push_back(static_cast<char>(num % 10) + '0');
    }
    std::reverse(result.begin(), result.end());
    return result;
}

template<typename Type>
constexpr std::string member_tag() {
    if constexpr (std::is_same_v<Type, bool>) {
        return "b";
    } else if constexpr (std::is_same_v<Type, uint8_t>) {
        return "u8";
    } else if constexpr (std::is_same_v<Type, uint16_t>) {
        return "u16";
    } else if constexpr (std::is_same_v<Type, float>) {
        return "f32";
    } else if constexpr (std::is_same_v<Type, double>) {
        return "f64";
    } else if constexpr (std::is_same_v<Type, std::string>) {
        return "s";
    } else if constexpr (is_std_vector_v<Type>) {
        return "v";
    } else if constexpr (is_std_array_v<Type>) {
        std::string tag = "a";
        tag.append(to_string(std::tuple_size_v<Type>));
        tag.append(member_tag<typename Type::value_type>());
        return tag;
    } else {
        static_assert(!std::is_same_v<Type, Type>, "Type Not suppoted");
    }
}

template<typename T>
constexpr auto get_header() {
    return to_string_view([]() {

        auto header = std::string{};

        auto append_member_tags = [&](auto const &... es) {
            ([&](auto const & e) {
                using Type = std::remove_cvref_t<decltype(e)>;
                header.append(member_tag<Type>());          
            }(es), ...);
        };

        std::apply(append_member_tags, destructure(T{}));

        return header;
    });
}

constexpr std::string make_string(std::string_view v, int num) {
    std::string result{v};
    for (int i = 1; i < num; ++i) {
        result.append(v);
    }
    return result;
}


template<uint8_t Id, typename T>
struct Message {
    static constexpr uint8_t id = Id;
    using Type = T;
};

template<typename... T>
struct TypeList;

template<typename T>
struct TypeList<T> {
    using Head = T;
};

template<typename T, typename... Ts>
struct TypeList<T, Ts...> {
    using Head = T;
    using Tail = TypeList<Ts...>;
};

// Helper to check if a value exists in a pack
template <auto Val, auto... Rest>
constexpr bool is_contained = ((Val == Rest) || ...);

// Recursive check for uniqueness
template <auto... Is>
struct are_unique : std::true_type {};

template <auto First, auto... Rest>
struct are_unique<First, Rest...> 
    : std::bool_constant<!is_contained<First, Rest...> && are_unique<Rest...>::value> {};

template <auto...Ts>
constexpr bool are_unique_v = are_unique<Ts...>::value;

// Helper to check if a value exists in a pack
template <typename Val, typename... Rest>
constexpr bool is_contained_type = ((std::is_same_v<Val, Rest>) || ...);

// Recursive check for uniqueness
template <typename... Is>
struct are_unique_types : std::true_type {};

template <typename First, typename... Rest>
struct are_unique_types<First, Rest...> 
    : std::bool_constant<!is_contained_type<First, Rest...> && are_unique_types<Rest...>::value> {};

template <typename...Ts>
constexpr bool are_unique_types_v = are_unique_types<Ts...>::value;

// Example Usage
static_assert(are_unique<1, 2, 3, 4>::value, "Must be unique!"); // Passes



template<auto Id, typename T>
struct TypeId {
    static constexpr auto id = Id;
    using Type = T;
};

template<typename T>
struct Case {
    using Type = T;
};

struct Default{};

template<typename... Types>
struct TypeSwitch {

    using Id = std::remove_cvref_t<decltype(TypeList<Types...>::Head::id)>;

    static_assert(are_unique_v<Types::id...>, "IDs must be unique!");

    template<typename Callable,typename...Args>
    constexpr auto operator()(Id const & id, Callable&& f, Args &&...args) {
        
        using ReturnType = decltype(f.template operator()(Default{}, args...));

        return dispatch_impl<ReturnType, Callable, Types...>(id, std::forward<Callable>(f), std::forward<Args>(args)...);
    }

private:

    template<typename ReturnType, typename Callable, typename T, typename... Ts, typename... Args>
    constexpr auto dispatch_impl(Id const & id, Callable&& callable, Args &&... args) {
        switch (id) {
            case T::id: 
                if constexpr (requires { callable.template operator()(Case<typename T::Type>{}, std::forward<Args>(args)...); }) {
                    return callable.template operator()(Case<typename T::Type>{}, std::forward<Args>(args)...);
                } else {
                    return callable.template operator()(Default{}, std::forward<Args>(args)...);
                } 
            default: 
                return dispatch_impl<ReturnType, Callable, Ts...>(id, std::forward<Callable>(callable), std::forward<Args>(args)...);
        }
    }

    template<typename ReturnType, typename Callable, typename... Args>
    constexpr auto dispatch_impl(Id const id, Callable&& callable, Args&&... args) {
        return callable.template operator()(Default{}, std::forward<Args>(args)...);
    }

};

struct Payload1 { 
    static constexpr std::uint8_t id = 2;
    bool b;
    uint8_t u8;
    uint16_t u16;
    float f32;
    double f64;
    std::vector<double> vf64;
    std::array<uint8_t, 100> a10u8;
};


struct Payload2 { 
    static constexpr std::uint8_t id = 2;
    bool b;
    uint8_t u8;
    uint16_t u16;
    float f32;
    double f64;
    std::vector<double> vf64;
    std::array<uint8_t, 1> a10u8;
};



template<typename... Message>
struct Messages {

    using Dispatcher = TypeSwitch<Message...>;
    using Variant = std::variant<typename Message::Type...>;

    using Id = typename Dispatcher::Id;
    
    static_assert(are_unique_v<Message::id...>, "IDs must be unique!");
    static_assert(are_unique_types_v<typename Message::Type...>, "Types must be unique!");

    //TODO: If needed
    template<Id id>
    using Type = int;

    template<typename Type>
    static Id get_id() {
        
        static_assert((std::is_same_v<typename Message::Type, Type> || ...));

        Id id{}; 

        ([&](){
            if constexpr (std::is_same_v<typename Message::Type, Type>) {
                id = Message::id;
                return true;
            } else {
                return false;
            }
        }() || ...);

        return id;
    }
};

template<typename... Ts>
struct Cases : Ts... {
    using Ts::operator()...;
};

enum class Types {
    Int,
    Float,
    Double
};

std::ostream & operator<<(std::ostream & os, Types const & t) {

    switch (t) {
        case Types::Int: os << "Types::Int"; break;
        case Types::Float: os << "Types::Float"; break;
        case Types::Double: os << "Types::Double"; break;    
    }
    
    return os;

}
using NumericMessages = Messages<TypeId<Types::Int, int>, TypeId<Types::Float, float>, TypeId<Types::Double, double>>;

int main(int argc, char ** argv) {


    std::cout << "Id " << NumericMessages::get_id<int>() << std::endl; 
    static_assert(std::is_same_v<NumericMessages::Type<Types::Int>, int>); 
    NumericMessages::Dispatcher{}(
        Types::Int,
        Cases {
            [](Case<int>) {return 'i';},
            [](Case<float>) {return 'f';},
            [](Case<double>) {return 'd';},
            [](Default) {return '-';}
        }
    );
    // std::cout << i << std::endl;
    // constexpr auto make = [](){
    //     return make_string("hello", 3);
    // };
    // constexpr static auto c = to_string_view(make);
    // constexpr static auto h = get_header<Payload1>();
    // std::cout << get_header<Payload1>() << std::endl;

}

