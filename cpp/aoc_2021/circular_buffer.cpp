#include <algorithm>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>
#include <stdexcept>
#include <iterator>
#include <vector>

template<typename T, std::size_t Capacity>
class CircularBuffer {
public:

    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = T const &;
    using pointer = T*;
    using const_pointer = T const *;
    using iterator = pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    CircularBuffer() = default;
    explicit CircularBuffer(size_type count);
    explicit CircularBuffer(size_type count, const_reference t);
    CircularBuffer(std::initializer_list<T> init);
    template <std::input_iterator InputIterator> explicit CircularBuffer(InputIterator first, InputIterator last);

    template<std::size_t OtherCapacity> constexpr CircularBuffer(const CircularBuffer<T, OtherCapacity>& other);
    template<std::size_t OtherCapacity> constexpr CircularBuffer(CircularBuffer<T, OtherCapacity>&& other);

    template <std::input_iterator InputIterator> void assign(InputIterator first, InputIterator last);
    void assign(std::initializer_list<T> list);
    void assign(size_type count, const_reference value);


    template<std::size_t OtherCapacity> constexpr CircularBuffer& operator=(const CircularBuffer<T, OtherCapacity>& other);
    template<std::size_t OtherCapacity> constexpr CircularBuffer& operator=(CircularBuffer<T, OtherCapacity>&& other);
    
    // Element Acccess

    constexpr const_reference at(size_type pos) const;
    constexpr reference at(size_type pos);

    constexpr const_reference operator[](size_type pos) const noexcept;
    constexpr reference operator[](size_type pos) noexcept;

    constexpr const_reference front() const noexcept;
    constexpr reference front() noexcept;

    constexpr const_reference back() const noexcept;
    constexpr reference back() noexcept;

    constexpr const_pointer data() const noexcept;
    constexpr pointer data() noexcept;

    // Iterators

    constexpr iterator begin() noexcept;
    constexpr iterator end() noexcept;
    constexpr const_iterator begin() const noexcept;
    constexpr const_iterator end() const noexcept;
    
    constexpr const_iterator cbegin() const noexcept;
    constexpr const_iterator cend() const noexcept;

    constexpr reverse_iterator rbegin() noexcept;
    constexpr reverse_iterator rend() noexcept;
    constexpr const_reverse_iterator rbegin() const noexcept;
    constexpr const_reverse_iterator rend() const noexcept;

    constexpr const_reverse_iterator crbegin() const noexcept;
    constexpr const_reverse_iterator crend() const noexcept;

    // Capacity

    constexpr bool empty() const;
    constexpr bool full() const;
    constexpr size_type size() const;
    constexpr size_type capacity() const;
    constexpr size_type max_size() const;

    // Modifiers

    constexpr void clear() noexcept;

    constexpr iterator insert(const_iterator pos, const_reference value);
    constexpr iterator insert(const_iterator pos, T&& value);
    constexpr iterator insert(const_iterator pos, size_type count, const_reference value);
    template <std::input_iterator InputIterator> constexpr iterator insert(const_iterator pos, InputIterator first, InputIterator last);

    template<typename... Args> constexpr iterator emplace(const_iterator pos, Args&&... args);

    iterator erase(iterator pos) noexcept(std::is_nothrow_move_constructible_v<T>);
    iterator erase(const_iterator pos) noexcept(std::is_nothrow_move_constructible_v<T>);
    iterator erase(iterator first, iterator last) noexcept(std::is_nothrow_move_constructible_v<T>);
    iterator erase(const_iterator first, const_iterator last)noexcept(std::is_nothrow_move_constructible_v<T>);
    
    constexpr void push_front(const_reference t);
    constexpr void push_front(T && t);
    constexpr void push_back(const_reference t);
    constexpr void push_back(T && t);

    template<typename... Args> constexpr void emplace_front(Args&&... args);
    template<typename... Args> constexpr void emplace_back(Args&&... args);

    constexpr void pop_front();
    constexpr void pop_back();

    constexpr void resize(size_type count);
    constexpr void resize(size_type count, const_reference t);

    constexpr void swap(CircularBuffer& other);

    friend constexpr void swap(CircularBuffer& lhs, CircularBuffer& rhs);

    constexpr ~CircularBuffer();

    template <std::size_t OtherCapacity>
    friend constexpr bool operator==(CircularBuffer const & lhs, CircularBuffer<T, OtherCapacity> const & rhs) noexcept;

    template <std::size_t OtherCapacity>
    friend constexpr auto operator<=>(CircularBuffer const & lhs, CircularBuffer<T, OtherCapacity> const & rhs) noexcept;

private:

    template <std::input_iterator InputIterator> constexpr iterator insert(size_type index, InputIterator first, InputIterator last);
    template <std::forward_iterator ForwardIterator> constexpr iterator insert(size_type index, ForwardIterator first, ForwardIterator last);

    iterator erase(size_type pos);
    iterator erase(size_type first, size_type last);

    inline constexpr pointer ptr(size_type i) noexcept { return std::launder(reinterpret_cast<pointer>(&m_data[i]));}
    inline constexpr const_pointer ptr(size_type i) const noexcept{ return std::launder(reinterpret_cast<const_pointer>(&m_data[i]));}

    inline constexpr reference ref(size_type i) noexcept{ return *ptr(i);}
    inline constexpr const_reference ref(size_type i) const noexcept{ return *ptr(i);}

    using Storage = std::aligned_storage_t<sizeof(T), alignof(T)>;
    
    Storage m_data[Capacity];
    size_type m_size = 0;

};


#include <cstdlib>
#include <format>
#include <iostream>

int main(int argc, char const *argv[]) {

    auto vec_1 = CircularBuffer<int, 30>{2, 3, 5, 6};
    vec_1.emplace_back(1);
    vec_1.emplace_back(2);
    vec_1.emplace_back(3);
    vec_1.emplace_back(4);
    vec_1.emplace_back(5);
    vec_1.emplace_back(6);

    auto vec_2 = CircularBuffer<int, 30>{2, 3, 5, 6};
    vec_2.emplace_back(1);
    vec_2.emplace_back(2);
    vec_2.emplace_back(3);
    vec_2.emplace_back(4);
    vec_2.emplace_back(5);
    vec_2.emplace_back(6);
    std::generate_n(
        std::back_insert_iterator<CircularBuffer<int, 30>>(vec_1),
            // Or use std::back_inserter helper
            // Or use std::back_insert_iterator(v) C++17's syntax
        10,
        [n = 0]() mutable { return ++n; }
    );

    if(vec_1 > vec_2) {

    }

    auto std_vec_1 = std::vector<int>{2, 3, 5, 6};
    std_vec_1.emplace_back(1);
    std_vec_1.emplace_back(2);
    std_vec_1.emplace_back(3);
    std_vec_1.emplace_back(4);
    std_vec_1.emplace_back(5);
    std_vec_1.emplace_back(6);

    auto std_vec_2 = std::vector<int>{2, 3, 5, 6};
    std_vec_2.emplace_back(1);
    std_vec_2.emplace_back(2);
    std_vec_2.emplace_back(3);
    std_vec_2.emplace_back(4);
    std_vec_2.emplace_back(5);
    std_vec_2.emplace_back(6);
    std::generate_n(
        std::back_insert_iterator(std_vec_1),
            // Or use std::back_inserter helper
            // Or use std::back_insert_iterator(v) C++17's syntax
        10,
        [n = 0]() mutable { return ++n; }
    );


    for(auto const e : vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n";
    for(auto const e : std_vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n--------------------------------------------" << std::endl;

    vec_1.erase(vec_1.begin(), vec_1.begin() + 3);
    std_vec_1.erase(std_vec_1.begin(), std_vec_1.begin() + 3);

    for(auto const e : vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n";
    for(auto const e : std_vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n--------------------------------------------" << std::endl;

    vec_1.resize(11, 22);
    std_vec_1.resize(11, 22);

    for(auto const e : vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n";
    for(auto const e : std_vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n--------------------------------------------" << std::endl;

    std::sort(vec_1.begin(), vec_1.end());
    std::sort(std_vec_1.begin(), std_vec_1.end());
    for(auto const e : vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n";
    for(auto const e : std_vec_1) {
        std::cout << e << " ";
    }
    std::cout << "\r\n--------------------------------------------" << std::endl;
    return 0;
}
