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

    explicit CircularBuffer(size_type count) {
        insert(begin(), count, T{});
    }

    explicit CircularBuffer(size_type count, const_reference t) {
        insert(begin(), count, t);
    }

    template <std::input_iterator InputIterator>
    explicit CircularBuffer(InputIterator first, InputIterator last) {
        insert(begin(), first, last);
    }

    CircularBuffer(std::initializer_list<T> init) {
        insert(begin(), init.begin(), init.end());
    }

    void assign(size_type count, const_reference value) {
        clear();
        insert(begin(), count, value);
    }
    template <std::input_iterator InputIterator>
    void assign(InputIterator first, InputIterator last) {
        clear();
        insert(begin(), first, last);        
    }
    void assign(std::initializer_list<T> list) {
        assign(list.begin(), list.end());
    }

    template<std::size_t OtherCapacity>
    constexpr CircularBuffer(const CircularBuffer<T, OtherCapacity>& other) {
        for (size_type i = 0; i < other.m_size; ++i) {
            std::construct_at(ptr(i), other[i]);
        }

        m_size = other.m_size;
    }

    template<std::size_t OtherCapacity>
    constexpr CircularBuffer& operator=(const CircularBuffer<T, OtherCapacity>& other) {
        if (this == &other) {
            return *this;
        }

        clear();

        for (size_type i = 0; i < other.m_size; ++i) {
            std::construct_at(ptr(i), other[i]);
        }

        m_size = other.m_size;
        return *this;
    }

    template<std::size_t OtherCapacity>
    constexpr CircularBuffer(CircularBuffer<T, OtherCapacity>&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        for (size_type i = 0; i < other.m_size; ++i) {
            std::construct_at(ptr(i), std::move(other[i]));
        }

        m_size = other.m_size;
        other.clear();
    }

    template<std::size_t OtherCapacity>
    constexpr CircularBuffer& operator=(CircularBuffer<T, OtherCapacity>&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        if (this == &other) {
            return *this;
        }

        clear();

        for (size_type i = 0; i < other.m_size; ++i) {
            std::construct_at(ptr(i), std::move(other[i]));
        }

        m_size = other.m_size;
        other.clear();

        return *this;
    }
    
    // Element Acccess

    constexpr const_reference at(size_type pos) const {
        if(pos >= m_size) {
            throw std::out_of_range();
        }

        return ref(pos);
    }
    constexpr reference at(size_type pos) {
        if(pos >= m_size) {
            throw std::out_of_range();
        }

        return ref(pos);
    }

    constexpr const_reference operator[](size_type pos) const noexcept { return ref(pos);}
    constexpr reference operator[](size_type pos) noexcept { return ref(pos);}

    constexpr const_reference front() const noexcept { return ref(0); }
    constexpr reference front() noexcept { return ref(0);}

    constexpr const_reference back() const noexcept { return ref(m_size - 1); }
    constexpr reference back() noexcept { return ref(back); }

    constexpr const_pointer data() const noexcept { return ptr(0);}
    constexpr pointer data() noexcept { return ptr(0); }  

    // Iterators

    constexpr iterator begin() noexcept { return ptr(0);} 
    constexpr iterator end() noexcept { return ptr(m_size);} 
    constexpr const_iterator begin() const noexcept { return ptr(0); } 
    constexpr const_iterator end() const noexcept { return ptr(m_size); }   
    
    constexpr const_iterator cbegin() const noexcept { return ptr(0); } 
    constexpr const_iterator cend() const noexcept { return ptr(m_size); }   

    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{end()};}
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{begin()};}
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{end()};}
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{begin()};}

    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{cend()};}
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{cbegin()};}

    // Capacity

    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr bool full() const noexcept { return m_size == Capacity; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }


    // Modifiers

    constexpr void clear() noexcept {
        std::destroy_n(begin(), m_size);
        m_size = 0;
    }

    constexpr iterator insert(const_iterator pos, const_reference value)
    noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_copy_constructible_v<T>) {
        auto const distance = std::distance(cbegin(), pos);
        for(auto i = m_size; i != distance; --i) {
            std::construct_at(ptr(i), std::move(ref(i - 1)));
        }
        std::construct_at(ptr(distance), value);
        ++m_size;
        return std::next(begin(), distance);
    }
    constexpr iterator insert(const_iterator pos, T&& value)
    noexcept(std::is_nothrow_move_constructible_v<T>) {
        auto const distance = std::distance(cbegin(), pos);
        for(auto i = m_size; i != distance; --i) {
            std::construct_at(ptr(i), std::move(ref(i - 1)));
        }
        std::construct_at(ptr(distance), std::move(value));
        ++m_size;
        return std::next(begin(), distance);
    }
    constexpr iterator insert(const_iterator pos, size_type count, const_reference value)
    noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_copy_constructible_v<T>) {
        auto const distance = std::distance(cbegin(), pos);
        for(auto i = m_size; i != distance; --i) {
            std::construct_at(ptr(i + count - 1), std::move(ref(i - 1)));
        }
        for(auto i = size_type{0}; i < count; ++i) {
            std::construct_at(ptr(distance + i), value);
            ++m_size;
        }
        
        return std::next(begin(), distance + count);
    }
    template <std::input_iterator InputIterator>
    constexpr iterator insert(const_iterator pos, InputIterator first, InputIterator last)
    noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_copy_constructible_v<T>) {
        return insert(static_cast<size_type>(std::distance(begin(), pos)), first, last);
    }
    template <std::input_iterator InputIterator>
    constexpr iterator insert(iterator pos, InputIterator first, InputIterator last)
    noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_copy_constructible_v<T>) {
        return insert(static_cast<size_type>(std::distance(begin(), pos)), first, last);
    }

    template<typename... Args>
    constexpr iterator emplace(const_iterator pos, Args&&... args)
    noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_constructible_v<T, Args...>) {
        auto const distance = std::distance(cbegin(), pos);
        for(auto i = m_size; i != distance; --i) {
            std::construct_at(ptr(i), std::move(ref(i - 1)));
        }
        std::construct_at(ptr(distance), std::forward<Args>(args)...);
        ++m_size;
        return std::next(begin(), distance);
    }

    iterator erase(iterator pos) noexcept(std::is_nothrow_move_constructible_v<T>) {
        return erase(std::distance(begin(), pos));
    }
    iterator erase(const_iterator pos) noexcept(std::is_nothrow_move_constructible_v<T>) {
        return erase(std::distance(cbegin(), pos));
    }
    iterator erase(iterator first, iterator last) noexcept(std::is_nothrow_move_constructible_v<T>) {
        return erase(std::distance(begin(), first), std::distance(begin(), last));
    }
    iterator erase(const_iterator first, const_iterator last)noexcept(std::is_nothrow_move_constructible_v<T>) {
        return erase(std::distance(cbegin(), first), std::distance(cbegin(), last));
    }
    
    constexpr void push_back(const_reference t) {

        if (m_size >= Capacity) {
            throw std::bad_alloc{};
        }

        std::construct_at(ptr(m_size), t);
        ++m_size;
    }

    constexpr void push_back(T && t) {

        if (m_size >= Capacity) {
            throw std::bad_alloc{};
        }

        std::construct_at(ptr(m_size), std::move(t));
        ++m_size;
    }

    template<typename ...Args>
    constexpr void emplace_back(Args&&... args) {
        
        if (m_size >= Capacity) {
            throw std::bad_alloc{};
        }

        std::construct_at(ptr(m_size), std::forward<Args>(args)...);
        ++m_size;
    }

    constexpr void pop_back() {
        std::destroy_at(begin());
        --m_size;
    }

    constexpr void resize(size_type count) noexcept(std::is_nothrow_move_constructible_v<T>) {
        if(count == m_size) {
            return;
        } else if (count > m_size) {
            insert(end(), count - m_size, T{});
        } else {
            erase(count , m_size);
        }
    }

    constexpr void resize(size_type count, const_reference t) noexcept(std::is_nothrow_move_constructible_v<T>) {
        if(count == m_size) {
            return;
        } else if (count > m_size) {
            insert(end(), count - m_size, t);
        } else {
            erase(count , m_size);
        }
    }

    constexpr void swap(CircularBuffer& other) noexcept(std::is_nothrow_swappable_v<T> && std::is_nothrow_move_constructible_v<T>) {

        if (this == &other) {
            return;
        }

        const auto common = m_size < other.m_size ? m_size : other.m_size;

        for (auto i = size_type{0}; i < common; ++i) {
            std::swap((*this)[i], other[i]);
        }

        if (m_size > other.m_size) {
            for (auto i = common; i < m_size; ++i) {
                std::construct_at(other.ptr(i), std::move((*this)[i]));
                std::destroy_at(ptr(i));
            }
        } else if (other.m_size > m_size) {
            for (auto i = common; i < other.m_size; ++i) {
                std::construct_at(ptr(i), std::move(other[i]));
                std::destroy_at(other.ptr(i));
            }
        }

        std::swap(m_size, other.m_size);
    }

    friend constexpr void swap(CircularBuffer& lhs, CircularBuffer& rhs) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    constexpr ~CircularBuffer() {
        std::destroy_n(cbegin(), m_size);
        m_size = 0;
    }

    template <std::size_t OtherCapacity>
    friend constexpr bool operator==(CircularBuffer const & lhs, CircularBuffer<T, OtherCapacity> const & rhs) noexcept
    requires std::equality_comparable<T> {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    template <std::size_t OtherCapacity>
    friend constexpr auto operator<=>(CircularBuffer const & lhs, CircularBuffer<T, OtherCapacity> const & rhs) noexcept
    requires std::three_way_comparable<T> {
        return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), std::compare_three_way{});
    }

private:

    template <std::input_iterator InputIterator>
    constexpr iterator insert(size_type index, InputIterator first, InputIterator last) {

        if (index > m_size) {
            return end();
        }

        iterator result = std::next(begin(), index);

        for (; first != last; ++first) {
            if (m_size >= Capacity) {
                break;
            }

            insert(cbegin() + index, *first);
            ++index;
        }

        return result;
    }

    template <std::forward_iterator ForwardIterator>
    constexpr iterator insert(size_type index, ForwardIterator first, ForwardIterator last) {

        if (index > m_size) {
            return end();
        }

        auto count = static_cast<size_type>(std::distance(first, last));

        if (count == 0) {
            return begin() + index;
        }

        if (m_size + count > Capacity) {
            return end(); // not enough capacity
        }

        for (auto i = m_size; i > index; --i) {
            std::construct_at(ptr(i + count - 1), std::move(ref(i - 1)));
            std::destroy_at(ptr(i - 1));
        }

        for (auto out = index; first != last; ++first, ++out) {
            std::construct_at(ptr(out), *first);
        }

        m_size += count;

        return std::next(begin(), index);
    }

    iterator erase(size_type pos) {

        std::destroy_at(ptr(pos));
        --m_size;

        for(auto i = pos; i != m_size; i++) {
            std::construct_at(ptr(i), std::move(ref(i + 1)));
        }

        return std::next(begin(), pos);
    }

    iterator erase(size_type first, size_type last) {

        for(auto i = first; i != last; ++i) {
            std::destroy_at(ptr(i));
        }

        auto const distance = (last - first);
        for(auto i = last; i != m_size; i++, ++first) {
            std::construct_at(ptr(first), std::move(ref(i)));
        }

        m_size -= distance;

        return std::next(begin(), last);
    }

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
