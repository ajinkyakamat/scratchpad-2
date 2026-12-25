#include <bit>
#include <cstring>
#include <iostream>

struct dummy {
    int val;
    dummy() = delete;
    dummy(int x) : val{x} {};
    dummy(dummy const& src) = default;
    dummy(dummy&&) = default;
    dummy& operator=(dummy const&) = default;
    dummy& operator=(dummy&&) = default;
    ~dummy() = default;
    operator int() { return val; }
};

// using data_t = unsigned int;
using data_t = dummy;

template<typename T>
struct some_chars {
    unsigned char arr[sizeof(T)] = {};
};

template <typename T>
T bit_cast_with_struct(unsigned char* p) {
    some_chars<T> a;
    std::memcpy(a.arr, p, sizeof(T));
    return std::bit_cast<T>(a);
}

template <typename T>
T bit_cast_with_array(unsigned char* p) {
    std::byte storage[sizeof(T)];
    std::memcpy(storage, p, sizeof(T));
    return std::bit_cast<T>(storage);
}

template <typename T>
T direct_with_array(unsigned char* p) {
    T ret{42};
    std::memcpy(&ret, p, sizeof(T));
    return ret;
}

// might be any function, possibly c returning a raw stream of bytes
unsigned char* network() {
    static unsigned char ret[] = {
        'a', 'b', 'c', 'd', 'x', 'y', 'z', 't', '0', '1', '2', '3',
    };
    return ret;
};

int main() {
    auto* ptr = network();
    auto f = bit_cast_with_struct<data_t>(ptr);
    auto b = bit_cast_with_array<data_t>(ptr);
    auto t = direct_with_array<data_t>(ptr);
    std::cout << f << '\n';
    std::cout << b << '\n';
    std::cout << t << '\n';
}