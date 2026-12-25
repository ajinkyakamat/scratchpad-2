#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <iostream>
#include <iterator>
#include <optional>
#include <string_view>
#include <type_traits>

template<std::size_t Bits>
struct MakeUnsignedWithSizeOf; 

template<std::size_t Bits>
using MakeUnsignedWithSizeOfT = typename MakeUnsignedWithSizeOf<Bits>::Type; 

template<>
struct MakeUnsignedWithSizeOf<8> {
    using Type = std::uint8_t;
};

template<>
struct MakeUnsignedWithSizeOf<16> {
    using Type = std::uint16_t;
};

template<>
struct MakeUnsignedWithSizeOf<32> {
    using Type = std::uint32_t;
};

template<>
struct MakeUnsignedWithSizeOf<64> {
    using Type = std::uint64_t;
};

template<std::size_t Bits>
struct MakeSignedWithSizeOf {
    using Type = std::make_signed_t<MakeUnsignedWithSizeOfT<Bits>>;
};

template<std::size_t Bits>
using MakeSignedWithSizeOfT = typename MakeSignedWithSizeOf<Bits>::Type; 


template<typename Underlying, std::uint8_t NumFractionBits>
class FixedPoint;

template<typename Underlying, std::uint8_t NumFractionBits>
std::ostream& operator<<(std::ostream&, FixedPoint<Underlying, NumFractionBits> const &);

template<typename Underlying, std::uint8_t NumFractionBits>
std::istream& operator>>(std::istream&, FixedPoint<Underlying, NumFractionBits>&);

template<typename Underlying, std::uint8_t NumFractionBits>
class FixedPoint {
public:

    using UnderlyingType = Underlying;
    using UnsignedUnderlyingType = std::make_unsigned_t<Underlying>;

    static constexpr std::uint8_t num_fraction_bits = NumFractionBits;
    static constexpr UnsignedUnderlyingType scale = (UnsignedUnderlyingType{1} << num_fraction_bits);
    static constexpr UnsignedUnderlyingType fractional_mask = scale - 1;
    static constexpr UnsignedUnderlyingType integral_mask = ~fractional_mask;

    constexpr FixedPoint() = default;

    explicit constexpr FixedPoint(double value) noexcept
    : m_data{static_cast<UnderlyingType>(std::round(value * scale))} {

    }

    explicit constexpr FixedPoint(std::string_view view) : 
    m_data{[&](){
        auto fixed_point = from_chars(view);
        if(!fixed_point.has_value()) { throw 1; }
        return fixed_point.m_data;
    }()} {}

    static constexpr std::optional<FixedPoint> from_chars(std::string_view view) noexcept {

    }

    static constexpr std::optional<FixedPoint> from_double(double d) noexcept {

    }
    
    static constexpr std::optional<FixedPoint> from_bit_representation(
        Underlying integral_part, UnsignedUnderlyingType fractional_part
    ) noexcept {
        auto fp = FixedPoint{};
        fp.m_data = (integral_part << num_fraction_bits) + fractional_part;
        return fp;
    }

    static constexpr FixedPoint from_bit_representation(Underlying data) noexcept {
        auto fp = FixedPoint{};
        fp.m_data = data;
        return fp;
    }

    constexpr Underlying const & data() const noexcept {
        return m_data;
    }

    template<typename LHS> requires std::is_integral_v<LHS>
    friend FixedPoint operator+(LHS lhs, FixedPoint rhs) {
        return from_bit_representation((lhs << num_fraction_bits) + rhs.m_data);
    }

    template<typename RHS> requires std::is_integral_v<RHS>
    friend FixedPoint operator+(FixedPoint lhs, RHS rhs) {
        return from_bit_representation(lhs.m_data + (rhs << num_fraction_bits));
    }

    template<typename LHS> requires std::is_integral_v<LHS>
    friend FixedPoint operator-(LHS lhs, FixedPoint rhs) {
        return from_bit_representation((lhs << num_fraction_bits) - rhs.m_data);
    }

    template<typename RHS> requires std::is_integral_v<RHS>
    friend FixedPoint operator-(FixedPoint lhs, RHS rhs) {
        return from_bit_representation(lhs.m_data - (rhs << num_fraction_bits));
    }

    template<typename LHS> requires std::is_integral_v<LHS>
    friend FixedPoint operator*(LHS lhs, FixedPoint rhs) {
        return from_bit_representation((lhs << num_fraction_bits) - rhs.m_data);
    }

    template<typename RHS> requires std::is_integral_v<RHS>
    friend FixedPoint operator*(FixedPoint lhs, RHS rhs) {
        return from_bit_representation(lhs.m_data * (rhs << num_fraction_bits));
    }

private:

    friend class std::formatter<FixedPoint<Underlying, NumFractionBits>>;
    friend std::ostream& operator<< <>(std::ostream & os, FixedPoint const &);
    friend std::istream& operator>> <>(std::istream & os, FixedPoint &);

    Underlying m_data = 0;

};

template<typename Underlying, std::uint8_t NumFractionBits>
struct std::formatter<FixedPoint<Underlying, NumFractionBits>> {

    using UnderlyingType = typename FixedPoint<Underlying, NumFractionBits>::UnderlyingType;

    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    auto format(const FixedPoint<Underlying, NumFractionBits>& fp, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}", static_cast<double>(fp.m_data) / fp.scale); 
    }
};

template<typename Underlying, std::uint8_t NumFractionBits>
std::ostream& operator<<(std::ostream& os, FixedPoint<Underlying, NumFractionBits> const & fp) {
    std::format_to(std::ostreambuf_iterator<char>(std::cout), "{}", fp);
    return os;
}

template<typename Underlying, std::uint8_t NumFractionBits>
std::istream& operator>>(std::istream&, FixedPoint<Underlying, NumFractionBits>&);

using Q16o16 = FixedPoint<std::int32_t, 16>;

constexpr Q16o16 operator""_fp16(long double number) {
    return Q16o16{static_cast<double>(number)};
}

int main(int argc, char const *argv[]) {

    
    auto fp = 11.99999_fp16;

    auto fp2 = fp - 13;
    std::cout << std::format("{}", fp);
    return EXIT_SUCCESS;
}
