#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <chrono>

constexpr auto g_num_players = std::size_t{2};
constexpr auto g_max_duration = std::chrono::milliseconds{5000};

class Button {
public:

    void sample() {
        
    }

    bool state() {
        return true;
    }
};

class EdgeDetector {
public:

    enum class Edge {
        None,
        Rising,
        Falling
    };

    EdgeDetector() = default;

    explicit EdgeDetector(bool level)
    : m_last_level{level} {}

    void update(bool level) {

        if (m_last_level == level) {
            m_edge = Edge::None;
        } else {
            m_edge = m_last_level ? Edge::Rising : Edge::Falling;
        }
        
        m_last_level = level;
    }

    Edge edge() {
        return m_edge;
    }

private:

    Edge m_edge = Edge::None;
    bool m_last_level = false;
};

class Display {
public:

    void show(std::chrono::milliseconds, std::size_t player) {
        
    }

    void render() {

    }
};

struct Board {
    std::array<Button * const, g_num_players> buttons;
    Display * display;
};

Board setup() {
    return {};
}

void loop(Board& board) {

    static auto current_player = std::uint8_t{0};
    static auto player_time = std::array<std::chrono::milliseconds, g_num_players>{};
    static auto edge_detectors = std::array<EdgeDetector, g_num_players>{};

    auto now = std::chrono::steady_clock::now();
    auto static start_time = now;

    for(auto & button : board.buttons) {
        button->sample();
    }

    auto activeex_events = board.buttons | std::views::transform(
        [](auto & button) {
            auto const raw = button->state();
            
            return 
        }
    )

    player_time[current_player] = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time);
    if(player_time[current_player] > g_max_duration) {
        
    }

    if(board.buttons[current_player]->state()) {
        start_time = now;
        current_player = (current_player + 1) % g_num_players;
    }





    for(auto i = std::size_t{0}; i < g_num_players; ++i) {
        auto time_elapsed = std::clamp(
            std::chrono::milliseconds{0},
            g_max_duration,
            player_time[current_player]
        );
        board.display->show(player_time[current_player], i);
    }

    board.display->render();
}

int main(int argc, char const *argv[]) {
    
    auto board = setup();
    while(true) {
        loop(board);
    }

    return EXIT_SUCCESS;
}
