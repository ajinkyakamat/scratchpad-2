#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string_view>


class Ipv4Address {
public:

    Ipv4Address() = default;
    constexpr explicit Ipv4Address(uint32_t value) : m_data{value} {}
    
    constexpr std::array<std::uint8_t, 4> to_array() const noexcept {
        return std::bit_cast<std::array<std::uint8_t, 4>>(m_data);
    }

    constexpr static std::optional<Ipv4Address> from_string_view(std::string_view view) {
        return Ipv4Address{};
    }

    constexpr static Ipv4Address from_array(std::array<std::uint8_t, 4> const & array) {
        return Ipv4Address{std::bit_cast<std::uint32_t>(array)};
    }
    
private:

    uint32_t m_data = 0;
};

constexpr Ipv4Address operator"" _ipv4_address(char const * str, std::size_t len) {
    auto addr = Ipv4Address::from_string_view({str, len});
    if(not addr.has_value()) {
        throw std::invalid_argument("");
    }
    return addr.value();
}

class Ipv4Netmask {
public:

    Ipv4Netmask() = default;
    constexpr explicit Ipv4Netmask(uint32_t value) : m_data{value} {}
    
    constexpr std::array<std::uint8_t, 4> to_array() const noexcept {
        return std::bit_cast<std::array<std::uint8_t, 4>>(m_data);
    }

    constexpr static std::optional<Ipv4Netmask> from_string_view(std::string_view view) {
        return Ipv4Netmask{};
    }

    constexpr static Ipv4Netmask from_array(std::array<std::uint8_t, 4> const & array) {
        return Ipv4Netmask{std::bit_cast<std::uint32_t>(array)};
    }
    
private:

    uint32_t m_data = 0;
};

constexpr Ipv4Netmask operator"" _ipv4_netmask(char const * str, std::size_t len) {
    auto addr = Ipv4Netmask::from_string_view({str, len});
    if(not addr.has_value()) {
        throw std::invalid_argument("");
    }
    return addr.value();
}

class TcpSocket {
public:


private:
};


#include <cstdlib>
#include <iostream>
#include <format>

int main(int argc, char const *argv[]) {

    return EXIT_SUCCESS;
}
