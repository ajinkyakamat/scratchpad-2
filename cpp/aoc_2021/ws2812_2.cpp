#include <algorithm>
#include <array>
#include <cstdlib>
#include <chrono>
#include <cmath>
#include <type_traits>


#include <iostream>

class PwmGenerator {
public:

    using Callback = void (*)(void*);

    void start() {}

    void set_high_time(std::chrono::nanoseconds) {

    }

    void set_low_time(std::chrono::nanoseconds) {

    }

private:

    bool m_is_callback = false;
    Callback m_callback = nullptr;
    void * m_callback_obj = nullptr;

};

struct Rgb {
    std::uint8_t red;
    std::uint8_t green;
    std::uint8_t blue;
};

inline constexpr auto black = Rgb{0, 0, 0};
inline constexpr auto white = Rgb{255, 255, 255};
inline constexpr auto red = Rgb{255, 0, 0};
inline constexpr auto green = Rgb{0, 255, 0};
inline constexpr auto blue = Rgb{0, 0, 255};
inline constexpr auto yellow = Rgb{255, 255, 0};
inline constexpr auto cyan = Rgb{0, 255, 255};
inline constexpr auto magenta = Rgb{255, 0, 255};

struct Hsv {
    float hue = 0.0;
    float saturation = 0.0;
    float value = 0.0;

    Hsv() = default;

    Hsv(float h, float s, float v) : hue{h}, saturation{s}, value{v} {}

    explicit Hsv(Rgb const & rgb) {

        float const r = rgb.red / 255.0f;
        float const g = rgb.green / 255.0f;
        float const b = rgb.blue / 255.0f;

        float const maxv = std::max(r, std::max(g, b));
        float const minv = std::min(r, std::min(g, b));
        float const delta = maxv - minv;

        
        value = maxv;

        if (delta == 0.0f) {
            hue = 0.0f;
            saturation = 0.0f;
            return;
        }

        saturation = delta / maxv;

        if (maxv == r) {
            hue = 60.0f * ((g - b) / delta);
            if (hue < 0.0f) {
                hue += 360.0f;
            }
        } else if (maxv == g) {
            hue = 60.0f * (((b - r) / delta) + 2.0f);
        } else {
            hue = 60.0f * (((r - g) / delta) + 4.0f);
        }
    }


    explicit operator Rgb() {

        const float h = hue;
        const float s = saturation;
        const float v = value;

        const float c = v * s;
        const float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
        const float m = v - c;

        float rp = 0.0f;
        float gp = 0.0f;
        float bp = 0.0f;

        if (h < 60.0f) {
            rp = c; gp = x; bp = 0.0f;
        } else if (h < 120.0f) {
            rp = x; gp = c; bp = 0.0f;
        } else if (h < 180.0f) {
            rp = 0.0f; gp = c; bp = x;
        } else if (h < 240.0f) {
            rp = 0.0f; gp = x; bp = c;
        } else if (h < 300.0f) {
            rp = x; gp = 0.0f; bp = c;
        } else {
            rp = c; gp = 0.0f; bp = x;
        }

        return Rgb{
            static_cast<std::uint8_t>((rp + m) * 255.0f),
            static_cast<std::uint8_t>((gp + m) * 255.0f),
            static_cast<std::uint8_t>((bp + m) * 255.0f)
        };
    } 
};

using DisplayBuffer = std::array<Rgb, 64>;

class Renderer {
public:

    virtual void render(DisplayBuffer const & buffer) = 0;

};


class Ws2812 : public Renderer {
public:

    void render(DisplayBuffer const & buffer) override {
        m_leds = &buffer;
        m_pwm_generator->start();
    }



private:


    void callback() {
        if (m_current_led == m_leds->size()) {
            m_pwm_generator->set_high_time(m_time_reset_high);
            m_pwm_generator->set_low_time(m_time_reset_low);
            m_current_led = 0;
        } else {
            auto const code_to_send = get_current_color_byte() | m_current_bitmask;
            if(code_to_send) {
                m_pwm_generator->set_high_time(m_time_1_high);
                m_pwm_generator->set_low_time(m_time_1_low);
            } else {
                m_pwm_generator->set_high_time(m_time_0_high);
                m_pwm_generator->set_low_time(m_time_0_low);
            }
            if(m_current_bitmask == 0b1000'0000) {
                m_current_bitmask = 1;
                m_current_color++;
                if(m_current_color == 3) {
                    m_current_color = 0;
                    m_current_led++;
                } 
            } else {
                m_current_bitmask = m_current_bitmask << 1;
            }
        }
    }

    std::uint8_t get_current_color_byte() const {
        switch (m_current_color) {
        case 0: return (*m_leds)[m_current_led].green;
        case 1: return (*m_leds)[m_current_led].red;
        case 2: return (*m_leds)[m_current_led].blue;
        }

        return 0;
    }

    static void callback_trampoline(void * obj) {
        auto self = static_cast<Ws2812*>(obj);
        self->callback();
    }


    static constexpr std::chrono::nanoseconds m_time_0_high{350};
    static constexpr std::chrono::nanoseconds m_time_0_low{750};
    static constexpr std::chrono::nanoseconds m_time_1_high{800};
    static constexpr std::chrono::nanoseconds m_time_1_low{600};
    static constexpr std::chrono::nanoseconds m_time_reset_high{0};
    static constexpr std::chrono::nanoseconds m_time_reset_low{6000};

    DisplayBuffer const * m_leds;
    std::size_t m_current_led = 0;
    std::uint8_t m_current_color = 0;
    std::uint8_t m_current_bitmask = 0x01;
    
    PwmGenerator * m_pwm_generator = nullptr;
};

class Terminal : public Renderer {
public:

    void render(DisplayBuffer const & buffer) override {
        for(auto & led : buffer) {
            std::cout << "\033[48;2;" << +led.red << ';' << +led.green << ';' << +led.blue << "m \033[0m";
        }
        std::cout << "\033[2k\r";
        std::flush(std::cout);
    }

};

class Pattern {
public:

    virtual Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) = 0;

};

class Uniform : public Pattern {
public:

    Uniform(Rgb color) : m_color{color} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {
        return m_color;
    }

private:
    Rgb m_color;
};

template<std::size_t Size>
class Stripes : public Pattern {
public:
    Stripes(std::array<Rgb, Size> colors) : m_colors{colors} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {
        auto margin = static_cast<std::ptrdiff_t>(num_leds/2);
        if(index < -margin) {
            return m_colors.front();
        } else if (index > margin) {
            return m_colors.back();
        }

        std::size_t i = index + num_leds / 2;
        auto const section_size = (static_cast<float>(num_leds) / (m_colors.size()));
        auto const section = std::floor(i / section_size);

        if(section >= m_colors.size()) {
            return m_colors.back();
        }
        return m_colors[section];
    }

    std::array<Rgb, Size> m_colors;
};

class Rainbow : public Pattern {
public:

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {

        auto i = (index % num_leds + num_leds) % num_leds;
        auto hue = 360.0f*i/static_cast<float>(num_leds);
        auto hsv = Hsv{hue, 1.0f, 1.0f};
        return static_cast<Rgb>(hsv);
    }

};

template<std::size_t Size> 
class MultiGradient : public Pattern {
public:

    MultiGradient(std::array<Rgb, Size> colors)
    : m_colors{colors} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {

        auto margin = static_cast<std::ptrdiff_t>(num_leds/2);
        if(index < -margin) {
            return m_colors.front();
        } else if (index > margin) {
            return m_colors.back();
        }


        std::size_t i = index + num_leds / 2;
        auto const section_size = (num_leds / (m_colors.size() - 1));
        auto const section = i / section_size;

        auto const a = float(i % section_size) / section_size;

        auto color = Rgb{};
        auto const &color_1 = m_colors[section + 1];
        auto const & color_2 = m_colors[section];
        color.blue = color_2.blue + a * (color_1.blue - color_2.blue);
        color.red = color_2.red + a * (color_1.red - color_2.red);
        color.green = color_2.green + a * (color_1.green - color_2.green);   

        return color;
    }

private:
    std::array<Rgb, Size> m_colors;
};



// template<typename Clock>
using Clock = std::chrono::steady_clock;

class Blink : public Pattern {
public:

    Blink(Pattern & underlying_pattern, std::chrono::milliseconds on_time, std::chrono::milliseconds off_time)
    : m_underlying_pattern{&underlying_pattern}, m_on_time{on_time}, m_off_time{off_time} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {
        auto const now = Clock::now();
        
        if(now > m_switch_time) {
            m_switch_time = now + (m_is_on ? m_off_time : m_on_time); 
            m_is_on = !m_is_on;
        }

        return m_is_on ? m_underlying_pattern->compute_color_at(index, num_leds): black;
    }

private:

    Pattern * m_underlying_pattern;
    
    std::chrono::milliseconds m_on_time;
    std::chrono::milliseconds m_off_time;

    typename Clock::time_point m_switch_time{};
    bool m_is_on = false;
};

template<std::size_t N>
class Blink2 : public Pattern {
public:

    Blink2(Pattern & underlying_pattern, std::array<std::chrono::milliseconds, N> times)
    : m_underlying_pattern{&underlying_pattern}, m_times{times} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {

        auto const now = Clock::now();
        
        if(now > m_switch_time) {
            m_switch_time = now + m_times[m_index]; 
            m_index = (m_index + 1) % N;
        }

        return m_index % 2 ? black : m_underlying_pattern->compute_color_at(index, num_leds);
    }

private:

    Pattern * m_underlying_pattern;
    
    std::array<std::chrono::milliseconds, N> m_times;
    std::size_t m_index = 0;
 
    typename Clock::time_point m_switch_time{};
};

template<typename... Times>
auto make_blink(Pattern & underlying_pattern, Times... times){
    static auto constexpr n = sizeof...(times);
    return Blink2<n>{underlying_pattern, std::array<std::chrono::milliseconds, n>{times...}};
}

class Breath : public Pattern {
public:

    Breath(Pattern & underlying_pattern, float freq)
    : m_underlying_pattern{&underlying_pattern}, m_freq{freq} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {

        auto color = Hsv{m_underlying_pattern->compute_color_at(index, num_leds)};
        auto t = std::chrono::duration_cast<std::chrono::milliseconds>(m_start_time - Clock::now()).count() / 1000.0f;
        color.value = (1 + std::sin(2.0f * M_PI * m_freq * t)) / 2.0;
        return static_cast<Rgb>(color);
    }

private:

    Pattern * m_underlying_pattern;
    float m_freq;
    typename Clock::time_point m_start_time{};
};

class Animation {
public:

    virtual void animate(Pattern * pattern, DisplayBuffer & buffer) = 0;

};

class Static : public Animation {
public:

    void animate(Pattern * pattern, DisplayBuffer & buffer) override {
        for(auto i = std::size_t{0}; i < buffer.size(); ++i) {
            auto pattern_index = static_cast<std::ptrdiff_t>(i) - static_cast<std::ptrdiff_t>(buffer.size()/2);
            buffer[i] = pattern->compute_color_at(pattern_index, buffer.size());
        }
    }
};

class Loop : public Animation {
public:

    Loop(std::chrono::milliseconds tick, bool reverse = false)
    : m_is_reverse{reverse}, m_tick{tick}, m_event_time{Clock::now()} {}
    
    void animate(Pattern * pattern, DisplayBuffer & buffer) override {
        
        auto now = Clock::now();
        if(now > m_event_time + m_tick) {
            ++m_distance;
            if(m_distance == buffer.size()) {
                m_distance = 0;
            }
            m_event_time = now;
        }


        for(auto i = std::size_t{0}; i < buffer.size(); ++i) {
            auto t = ((i - m_distance) % buffer.size() + buffer.size()) % buffer.size() - buffer.size() / 2;
            buffer[i] = pattern->compute_color_at(t, buffer.size());
        }
    }

private:

    typename Clock::time_point m_event_time;
    std::chrono::milliseconds m_tick;
    bool m_is_reverse = 0; 
    std::size_t m_distance = 0;
};


class PingPong : public Animation {
public:

    PingPong(std::chrono::milliseconds tick, std::ptrdiff_t left, std::ptrdiff_t right)
    : m_tick{tick}, m_event_time{Clock::now()}, m_left{left}, m_right{right} {};

    void animate(Pattern * pattern, DisplayBuffer & buffer) override {
        
        
        auto now = Clock::now();
        if(now < m_event_time + m_tick) {
            return;
        }
        m_distance += m_is_reverse ? -1 : 1;
        m_event_time = now;
        if(m_distance == m_right) {
            m_is_reverse = true;
        } else if (m_distance == m_left) {
            m_is_reverse = false;
        }

        for(auto i = std::size_t{0}; i < buffer.size(); ++i) {
            buffer[i] = pattern->compute_color_at(i - buffer.size()/2 - m_distance, buffer.size());
        }
    }


private:

    typename Clock::time_point m_event_time;
    std::chrono::milliseconds m_tick;
    bool m_is_reverse = 0; 
    std::ptrdiff_t m_distance = 0;
    std::ptrdiff_t m_left = 0;
    std::ptrdiff_t m_right = 0;
    std::size_t m_end = 0;
};


class Block : public Pattern {
public:

    explicit Block(Rgb color, std::size_t size) : m_color{color}, m_size{size} {}

    Rgb compute_color_at(std::ptrdiff_t index, std::size_t num_leds) override {
        return (std::abs(index*2) < m_size) ? m_color : black;
    }
    
    std::size_t size() const noexcept {
        return m_size;
    }

private:

    Rgb m_color;
    std::size_t m_size;

};

template<typename... Colors>
auto make_multi_gradiant(Colors &&... colors) {
    return MultiGradient{std::array<Rgb, sizeof...(Colors)>{std::forward<Colors>(colors)...}};
}

template<typename... Colors>
auto make_stripes(Colors &&... colors) {
    return Stripes{std::array<Rgb, sizeof...(Colors)>{std::forward<Colors>(colors)...}};
}

#include <ratio>
#include <unistd.h>

template<typename Rep, typename Period>
void my_sleep(std::chrono::duration<Rep, Period> duration) {
    static_assert(
        std::ratio_greater_equal_v<Period, std::chrono::microseconds::period>,
        "Cannot sleep for durations less than 1 microseconds. Use duration of std::chrono::microseconds or longer"
    );
    usleep(std::chrono::duration_cast<std::chrono::microseconds>(duration).count());
}

int main(int argc, char const *argv[]) {
    
    using namespace std::chrono_literals;

    auto pwm = PwmGenerator{};

    auto block = Block(red, 2);
    auto police = make_multi_gradiant(red, white, blue, white, red);
    auto stripes = make_stripes(red, green, blue, magenta, cyan);

    auto loop = Loop(100ms);
    auto ping_pong = PingPong(50ms, -30, 30);

    auto constant = Uniform{red};
    auto rainbow = Rainbow{};

    auto blink = Blink{rainbow, 10ms, 500ms};
    auto blink2 = make_blink(police, 2010ms, 100ms, 400ms, 2r

        auto const residual_duration = loop_duration - loop_compute_duration;
        my_sleep(std::chrono::duration_cast<std::chrono::microseconds>(residual_duration));
    }


    return 0;
}
