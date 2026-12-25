#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <format>

template <std::size_t N>
struct FixedString {

    constexpr FixedString(const char (&str)[N]) {
        std::copy_n(str, N, m_data);
    }

    constexpr std::size_t size() const {
        return N;
    }

    constexpr char const * const data() const {
        return m_data;
    }

    constexpr char operator[](std::size_t i) const {
        return m_data[i];
    }

    char m_data[N];
};

template<auto Data>
consteval auto &make_static() {
    return Data;
}

template<FixedString string>
constexpr uint8_t const * const make_string_descriptor() {

    auto make_descriptor = [&](){

        auto constexpr size = (string.size() - 1)*2 + 2;
        auto descriptor = std::array<uint8_t, size>{};

        descriptor[0] = size;
        descriptor[1] = 0x03U; // String Descriptor
        
        for(auto i = std::size_t{0}; i < string.size() - 1; ++i) {
            descriptor[2*i + 2] = string[i];
            descriptor[2*i + 3] = 0x00;
        }

        return descriptor;
    };

    auto constexpr & descriptor = make_static<make_descriptor()>();

    return descriptor.data();
} 

struct BCD {

};

struct ID {

};

enum class DescriptorType : uint8_t {
    Device = 0x01,
    Qualifier = 0x06,
    InterfaceAssociation = 0x08,
    Interface = 0x04
};

enum class DeviceClass : uint8_t {

};

enum class DeviceSubClass : uint8_t {

};

enum class DeviceProtocol : uint8_t {

};

enum class InterfaceClass : uint8_t {

};

enum class InterfaceSubClass : uint8_t {

};

enum class InterfaceProtocol : uint8_t {

};

struct Id {

};

struct DeviceDescriptor {
    static constexpr std::uint8_t bLength = 18;
    static constexpr auto bDescriptorType = DescriptorType::Device;
    BCD bcdUSB;
    DeviceClass bDeviceClass;
    DeviceSubClass bDeviceSubClass;
    DeviceProtocol bDeviceProtocol;
    std::uint8_t bMaxPacketSize;
    Id idVendor;
    Id idProduct;
    BCD bcdDevice;
    std::uint8_t iManufacturer;
    std::uint8_t iProduct;
    std::uint8_t iSerialNumber;
    std::uint8_t bNumConfigurations;
};

struct DeviceQualifierDescriptor {
    static constexpr std::uint8_t bLength = 10;
    static constexpr auto bDescriptorType = DescriptorType::Qualifier;
    BCD bcdUSB;
    DeviceClass bDeviceClass;
    DeviceSubClass bDeviceSubClass;
    DeviceProtocol bDeviceProtocol;
    std::uint8_t bMaxPacketSize0;
    std::uint8_t bNumConfigurations;
    std::uint8_t bReserved;
};


struct InterfaceAssociationDescriptor {
    static constexpr std::uint8_t bLength = 8;
    static constexpr auto bDescriptorType = DescriptorType::InterfaceAssociation;
    std::uint8_t bFirstInterface;
    std::uint8_t bInterfaceCount;
    InterfaceClass bFunctionClass;
    InterfaceSubClass bFunctionSubClass;
    InterfaceProtocol bFunctionProtocol;
    std::uint8_t iFunction;
};

struct InterfaceDescriptor {
    static constexpr std::uint8_t bLength = 8;
    static constexpr auto bDescriptorType = DescriptorType::Interface;
    std::uint8_t bInterfaceNumber;
    std::uint8_t bAlternateSetting;
    std::uint8_t bNumEndpoints;
    InterfaceClass bInterfaceClass;
    InterfaceSubClass bInterfaceSubClass;
    InterfaceProtocol bInterfaceProtocol;
    std::uint8_t iInterface;
};

template<DeviceDescriptor device> 
constexpr uint8_t const * const make_device_descriptor() {
    return nullptr;
}

int main(int argc, char** argv) {

    auto constexpr fixed = FixedString{"Renesas"};
    for(auto i = std::size_t{0}; i < 16; ++i) {
        std::cout << fixed[i] << " ";
    }
    std::cout << std::endl;

    {
        auto descriptor = make_string_descriptor<fixed>();
        std::cout << "Size: " << +descriptor[0] << std::endl;
        for(auto i = std::size_t{0}; i < descriptor[0]; ++i) {
            std::cout << std::format("{}[0x{:02x}] ", descriptor[i], descriptor[i]);
        }
        std::cout << std::endl;
    }

    {
        auto descriptor = make_string_descriptor<"USB Demostration">();
        std::cout << "Size: " << +descriptor[0] << std::endl;
        for(auto i = std::size_t{0}; i < descriptor[0]; ++i) {
            std::cout << std::format("{}[0x{:02x}] ", descriptor[i], descriptor[i]);
        }
        std::cout << std::endl;
    }

    constexpr uint8_t const string_descriptor_us_en[] = {0x04, 0x03, 0x09, 0x04};

    uint8_t const * const string_table[] = {
        string_descriptor_us_en,
        make_string_descriptor<"Renesas">(),
        make_string_descriptor<"USB Demostration">(),
        make_string_descriptor<"Composite Devices">(),
        make_string_descriptor<"Full-Speed">(),
        make_string_descriptor<"Hi-Speed">(),
        make_string_descriptor<"0000000000001">()
    };

    return EXIT_SUCCESS;
}