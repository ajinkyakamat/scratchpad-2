#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

template <std::size_t N>
struct FixedString {

    using size_type = std::size_t;
    using CharT = char;

    constexpr static size_type npos = static_cast<size_type>(-1);

    constexpr FixedString(const CharT (&str)[N]) {std::copy_n(str, N, m_data);}

    constexpr size_type size() const {return N - 1;}
    constexpr size_type length() const {return N - 1;}

    constexpr size_type max_size() const {return N;}

    constexpr CharT const * const data() const {return m_data;}

    constexpr CharT const & operator[](size_type i) const {return m_data[i];}
    constexpr CharT const & at(size_type i) const {return m_data[i];}

    constexpr CharT const & front() const {return m_data[0];}
    constexpr CharT const & back() const {return m_data[size() - 1];}
    
    constexpr CharT const * const c_str() const {return m_data;}

    constexpr operator std::string_view() const noexcept {return {data(), size()};}

    template<size_type M>
    constexpr size_type find(FixedString<M> const & other, size_type pos = 0) const {
        return std::string_view{*this}.find(std::string_view{other}, pos);
    }

    constexpr size_type find(std::string_view const & other, size_type pos = 0) const {
        return std::string_view{*this}.find(other);
    }

    constexpr size_type find(CharT const * other, size_type pos, size_type count) const {
        return std::string_view{*this}.find(other, pos, count);
    }

    constexpr size_type find(CharT const * other, size_type pos = 0) const {
        return std::string_view{*this}.find(other, pos);
    }

    constexpr size_type find(CharT ch, size_type pos = 0) const noexcept {
        return std::string_view{*this}.find(ch, pos);
    }

    template<size_t M>
    constexpr size_type rfind(FixedString<M> const & other, size_type pos = 0) const {
        return std::string_view{*this}.rfind(std::string_view{other}, pos);
    }

    constexpr size_type rfind(std::string_view v, size_type pos = npos ) const noexcept{
        return std::string_view{*this}.rfind(v, pos);
    }

    constexpr size_type rfind(CharT ch, size_type pos = npos) const noexcept{
        return std::string_view{*this}.rfind(ch, pos);
    }

    constexpr size_type rfind(CharT const * s, size_type pos, size_type count) const {
        return std::string_view{*this}.rfind(s, pos, count);
    }

    constexpr size_type rfind(CharT const * s, size_type pos = npos) const {
        return std::string_view{*this}.rfind(s, pos);
    }

    template<size_type M>  
    [[nodiscard]] constexpr auto operator+(FixedString<M> const & other) const {
        CharT data[N + M - 1];
        std::copy_n(m_data, N, data);
        std::copy_n(other.data(), M, data + N - 1);
        return FixedString<N+M-1>{data};
    }

    [[nodiscard]] constexpr auto operator+(CharT ch) const {
        CharT data[N + 1];
        std::copy_n(m_data, N, data);
        data[N-1] = ch;
        data[N] = '\0'; 
        return FixedString<N+1>{data};
    }

    constexpr size_type copy(CharT * dest, size_type count, size_type pos = 0) const {
        return std::string_view{*this}.copy(dest, count, pos);
    }

    CharT m_data[N];
};

template<std::size_t N, std::size_t M>
constexpr std::strong_ordering operator<=>(FixedString<N> const & lhs, FixedString<M> const &rhs) noexcept {
    return std::string_view{lhs} <=> std::string_view{rhs};
}

template<std::size_t N>
constexpr std::strong_ordering operator<=>(char const * lhs, FixedString<N> const &rhs) noexcept {
    return lhs <=> std::string_view{rhs};
}

template<std::size_t N>
constexpr std::strong_ordering operator<=>(FixedString<N> const & lhs, char const * rhs) noexcept {
    return std::string_view{lhs} <=> rhs;
}

template<std::size_t N>
constexpr std::strong_ordering operator<=>(std::string const & lhs, FixedString<N> const &rhs) noexcept {
    return lhs <=> std::string_view{rhs};
}

template<std::size_t N>
constexpr std::strong_ordering operator<=>(FixedString<N> const & lhs, std::string const & rhs) noexcept {
    return std::string_view{lhs} <=> rhs;
}

template<std::size_t N>
constexpr std::strong_ordering operator<=>(std::string_view const & lhs, FixedString<N> const &rhs) noexcept {
    return lhs <=> std::string_view{rhs};
}

template<std::size_t N>
constexpr std::strong_ordering operator<=>(FixedString<N> const & lhs, std::string_view const & rhs) noexcept {
    return std::string_view{lhs} <=> rhs;
}

