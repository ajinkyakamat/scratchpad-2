#include <chrono>
#include <cstddef>
#include <cstdint>

class DigitalInput {
public:

    bool value();

private:

};

class Debouncer {
public:

    Debouncer(std::chrono::milliseconds debounce_time)
    : m_debounce_time{debounce_time} {}

    bool value() {
        return m_stable_state;
    }

    void loop_once(std::chrono::milliseconds duration_from_start, bool state) {

        if(m_input_state != state) {
            m_input_state = state;
            m_last_toggle_time = duration_from_start;
        }

        if(duration_from_start - m_last_toggle_time > m_debounce_time) {
            m_stable_state = m_input_state;
        }
    }

private:

    bool m_input_state = false;
    bool m_stable_state = false;
    std::chrono::milliseconds m_last_toggle_time = {};
    std::chrono::milliseconds m_debounce_time = std::chrono::milliseconds{20};
};

#include <cstdlib>



int main(int argc, char const *argv[]) {

    auto input = DigitalInput();

    return EXIT_SUCCESS;
}
