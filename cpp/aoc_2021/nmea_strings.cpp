#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <numeric>
#include <optional>
#include <string_view>
#include <tuple>
#include <vector>
#include <iterator>

template<typename Enum>
auto to_underlying(Enum e) {
    return static_cast<std::underlying_type_t<Enum>>(e);
}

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
    constexpr operator T() const; // non explicit
};

template<typename T>
constexpr auto destructure(T &&t) noexcept {
    
    using Type = std::decay_t<T>;

    if constexpr(!std::is_aggregate_v<Type>) {
        static_assert(false, "Only aggregate types a can be converted to tuple");
        return 0;
    } else

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        static_assert(false, "Max limit of 15 member variables reached");
        return 0;
    } else

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8, m9] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7, m8] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7, m8);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6, m7] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6, m7);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5, m6] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5, m6);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4, m5] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4, m5);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3, m4] = t;
        return std::forward_as_tuple(m0, m1, m2, m3, m4);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2, m3] = t;
        return std::forward_as_tuple(m0, m1, m2, m3);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType, AnyType>) {
        auto&& [m0, m1, m2] = t;
        return std::forward_as_tuple(m0, m1, m2);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType, AnyType>) {
        auto&& [m0, m1] = t;
        return std::forward_as_tuple(m0, m1);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type, AnyType>) {
        auto&& [m0] = t;
        return std::forward_as_tuple(m0);
    } else 

    if constexpr (is_aggregrate_constructible_v<Type>) {
        return std::forward_as_tuple();
    } else {
        return 0;
    }
}

#include <chrono>

namespace nmea {

enum class Status : char {
    DataValid = 'A',
    DataNotValid = 'V'
};

enum class Mode : char {
    Autonomous = 'A',
    DGPS = 'D',
    DR = 'E'
};

enum class Direction : char {
    East = 'E',
    North = 'N',
    South = 'S',
    West = 'W'
};

struct GeodicCoordinate {
    float value;
};

struct StationId {
    uint16_t value;
};

struct GlobalPositioningSystemFixedData {

    static constexpr std::string_view message_id = "GGA";

    enum class PositionFix {
        FixInvalue = 0,
        GpsSpsModeFixValid = 1,
        DifferentialGpsSpsModeFixValid = 2,
        DeadReckoningFixValid = 6,
    };

    std::chrono::milliseconds time;
    GeodicCoordinate latitude = {3342.6618};
    Direction north_south = Direction::North;
    GeodicCoordinate longitude  = {11751.3858};
    Direction east_west = Direction::West;
    PositionFix position_fix = {PositionFix::GpsSpsModeFixValid};
    std::uint8_t satellites_used = 10;
    float hdop = 1.2;
    float msl_altitude = 27.0;
    char msl_unit = 'M';
    float geoid_seperation = -34.2;
    char geoid_seperation_unit = 'M';
    std::optional<std::uint32_t> age_of_diff_corr = std::nullopt;
    StationId station_id = {0000};
};



struct GeographicPositionLatitudeLongitude {

    static constexpr std::string_view message_id = "GLL";

    GeodicCoordinate latitude;
    GeodicCoordinate longitude;
    std::chrono::milliseconds time;
    Status status;
    Mode mode;
};

struct GnssDopAndActiveSatellites {

    static constexpr std::string_view message_id = "GSA";

    enum class Mode1 : char {
        Manual = 'M',
        Automatic = 'A'
    };

    enum class Mode2 : std::uint8_t {
        FixNotAvailable = 1,
        TwoDimensional = 2,
        ThreeDimensional = 3 
    };

    Mode1 mode_1;
    Mode2 mode_2;
    std::array<std::optional<std::uint8_t>, 12> satellite_used;
    float pdop;
    float hdop;
    float vdop;

};

struct GnssSatellitesInView {

    static constexpr std::string_view message_id = "GSV";

    std::uint8_t number_of_messages;
    std::uint8_t message_number;
    std::uint8_t satellites_in_view;
    
    struct Satellite {
        std::uint8_t id;
        std::uint16_t elevation_in_degrees;
        std::uint16_t azimuth_in_degrees;
        std::optional<std::uint8_t> snr;
    };

    std::vector<Satellite> satellite = {{}, {}};
};


struct MskRecieverSignal {

    static constexpr std::string_view message_id = "MSS";

    std::uint8_t signal_strength;
    std::uint8_t snr;
    float beacon_frequency;
    std::uint16_t beacon_bit_rate;
    std::uint8_t channel_number;

};

struct RecommendedMinimumSpecificGnssData {

    static constexpr std::string_view message_id = "RMC";

    std::chrono::milliseconds time;
    Status status;
    float latitude;
    float longitude;
    float speed_over_ground_in_knot;
    float course_over_ground_in_degrees;
    std::chrono::year_month_day date;
    float magnetic_variation_in_degrees;
    Mode mode;
};

struct CourseOverGroundandGroundSpeed {

    static constexpr std::string_view message_id = "VTG";

    float course_in_degrees;
    std::optional<float> true_course_in_degrees;
    std::optional<float> magnetic_course_in_degrees;
    std::optional<float> speed_in_knots;
    std::optional<float> speed_in_kmph;
    Mode mode;
};

struct SiRFTimingMessage {

    static constexpr std::string_view message_id = "ZDA";

    std::chrono::seconds utc_time;
    std::uint8_t day;
    std::uint8_t month;
    std::uint16_t year;
    std::uint8_t local_offset_from_utc_hours;
    std::uint8_t local_offset_from_utc_minutes;

};

struct Proprietary {
    static constexpr std::string_view message_id = "140";
};

struct OkToSend {
    static constexpr std::string_view message_id = "150";


};

struct SetSerialPort {

    static constexpr std::string_view message_id = "$PSRF100";

    enum class Protocol : std::uint8_t {
        Sirf = 0,
        Nmea = 1
    };

    Protocol protocol;
    std::uint32_t baud;
    std::uint8_t data_bits;
    std::uint8_t stop_bits;
    bool parity;
};

namespace detail {

template<typename OutIterator, typename T>
bool compose(OutIterator out, T const & t);

template<typename OutIterator, typename Struct>
bool compose_struct(OutIterator out, Struct const & s);

template<typename OutIterator>
bool compose(OutIterator out, GeodicCoordinate const & t) {
    std::format_to(out, "{:08.4f}", t.value);
    return true;
}

template<typename OutIterator>
bool compose(OutIterator out, std::chrono::milliseconds const & time) {
    using namespace std::chrono;
    std::format_to(
        out, "{:02}{:02}{:02}.{:03}",
        time.count() / 3'600'000,
        time.count() / 60'000,
        time.count() / 1'000,
        time.count() % 1'000
    );
    return true;
}

template<typename OutIterator>
bool compose(OutIterator out, std::chrono::seconds const & time) {
    using namespace std::chrono;
    std::format_to(
        out, "{:02}{:02}{:02}",
        time.count() / 3'600,
        time.count() / 60,
        time.count() % 60
    );
    return true;
}

template<typename OutIterator, typename T>
requires (std::is_integral_v<T> || std::is_floating_point_v<T>)
bool compose(OutIterator out, T const & t) {
    if (std::is_same_v<T, char>) {
        *out = t;
    } else {
        std::format_to(out, "{}", t);
    }

    return true;
}

template<typename OutIterator, typename T>
requires (std::is_enum_v<T>)
bool compose(OutIterator out, T const & t) {
    compose(out, to_underlying(t));
    return true;
}

template<typename OutIterator, typename T>
bool compose(OutIterator out, std::optional<T> const & t) {
    if(t.has_value()) {
        detail::compose(out, t.value());
    }
    return true;
}

template<typename OutIterator, typename T>
bool compose(OutIterator out, std::vector<T> const & t) {
    for(auto const & e : t) {
        *out = ',';
        detail::compose(out, e);
    }
    return true;
}

template<typename OutIterator, typename T, std::size_t Size>
bool compose(OutIterator out, std::array<T, Size> const & t) {
    for(auto const & e : t) {
        *out = ',';
        detail::compose(out, e);
    }
    return true;
}

template<typename OutIterator>
bool compose(OutIterator out, StationId const & id) {
    std::format_to(out, "{:04}", id.value);
    return true;
}

template<typename OutIterator>
bool compose(OutIterator out, GnssSatellitesInView::Satellite const & satellite) {
    return compose_struct(out, satellite);
}

template<typename OutIterator, typename Struct>
bool compose_struct(OutIterator out, Struct const & s) {
    auto compose_member = [&](auto const & member){
        *out = ',';
        return detail::compose(out, member);
    };

    return std::apply([&](auto const &... members){
        return (compose_member(members) && ...) ;
    }, destructure(s));
}



} // namespace detail 

template<typename OutIterator, typename Message>
bool compose(OutIterator out, Message const & message) {
    return detail::compose_struct(out, message);
}


template<typename Message>
bool parse(Message & message) {
    return detail::compose(message);
}

} // namespace nmea


int main() {

    auto gga = nmea::GlobalPositioningSystemFixedData{};
    nmea::compose(std::ostream_iterator<char>(std::cout), gga);

    std::cout << "\r\n\r\n";

    auto gsv = nmea::GnssDopAndActiveSatellites{};
    nmea::compose(std::ostream_iterator<char>(std::cout), gsv);
    // nmea::parse(gga);
}