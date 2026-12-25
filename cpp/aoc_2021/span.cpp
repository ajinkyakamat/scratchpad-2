#include <cstddef>
#include <limits>
#include <stdexcept>

namespace fai {

inline constexpr std::size_t dynamic_extent = std::numeric_limits<std::size_t>::max();

template<typename T, size_t Extent = dynamic_extent>
class Span {
public:

    static constexpr std::size_t extent = Extent;

    using ElementType = T;
    using element_type = ElementType;
    // using 
    using SizeType = std::size_t;
    using size_type = SizeType;

    constexpr Span() noexcept;

    template<typename It >
    constexpr Span(It first, SizeType count) noexcept
    : m_data{&(*first)}, m_size{count} {}

    template<typename It >
    constexpr Span(It first, It last) noexcept
    : m_data{&(*first)}, m_size{std::distance(first, last)} {}

    template<
        typename U, std::size_t N,
        typename = typename std::enable_if<
            (Extent == dynamic_extent || N == dynamic_extent || Extent == N) &&
            std::is_convertible<U(*)[], T(*)[]>::value
        >::type
    >
    constexpr Span(Span<U, N>& other_span) noexcept 
    : m_data{other_span.data()}, m_size{other_span.size()} {}

    constexpr T const & at(SizeType index) const {
        if(m_size >= index) {
           throw std::out_of_range("Span Out of Range Error"); 
        }
        return m_data[index];
    }

    constexpr T & at(SizeType index) {
        if(m_size >= index) {
           throw std::out_of_range("Span Out of Range Error"); 
        }
        return m_data[index];
    }

    constexpr T & operator[](SizeType index) { return m_data[index];}
    constexpr T const & operator[](SizeType index) const noexcept { return m_data[index];}

    constexpr T & front() noexcept { return m_data[0];}
    constexpr T const & front() const noexcept { return m_data[0];}

    constexpr T & back() noexcept { return m_data[m_size - 1];}
    constexpr T const & back() const noexcept { return m_data[m_size - 1];}

    constexpr T* data() noexcept { return m_data; };
    constexpr T const * data() const noexcept { return m_data; };

    constexpr SizeType size() const noexcept { return m_size;}
    constexpr SizeType size_bytes() const noexcept { return m_size * sizeof(T);}

    constexpr bool empty() const noexcept { return m_size == 0; }

private:

    T * m_data = nullptr;
    size_type m_size = 0;;
};

template<class T>
auto make_span(T & t) {
    return Span<typename T::value_type, dynamic_extent>{t.begin(), t.size()};
}

template<class T>
auto make_span(T const & t) {
    return Span<typename T::value_type const, dynamic_extent>{t.begin(), t.size()};
}

template<class T, std::size_t N>
auto make_span(T (&arr)[N]) {
    return Span<T const, N>{arr, N};
}

template<class T, std::size_t N>
auto make_span(T const (&arr)[N]) {
    return Span<T const, N>{arr, N};
}


} // namespace fai


#include <cstdlib>
#include <array>
#include <vector>


void use_span(fai::Span<int> span ) {

}

int main(int argc, char const *argv[]) {

    auto arr = std::array<int, 4>{};
    auto const const_arr = std::array<int, 4>{};

    auto vec = std::vector<int>{};
    auto const const_vec = std::vector<int>{};

    int c_arr[5] = {};

    auto arr_span = fai::make_span(arr);
    auto const_arr_span = fai::make_span(const_arr);

    auto vec_span = fai::make_span(vec);
    auto const_vec_span = fai::make_span(const_vec);

    use_span(vec_span);
    use_span(arr_span);

    return EXIT_SUCCESS;
}
