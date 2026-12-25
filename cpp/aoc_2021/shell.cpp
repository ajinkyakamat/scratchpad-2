#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <functional>
#include <iostream>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <boost/range/algorithm/copy.hpp>

struct Command {

    using Callback = std::function<int(std::span<std::string_view const> split_view)>;

    std::string name;
    std::string help;
    Callback callback;
};

class Shell {
public:

    void register_command(Command && command) {
        m_commands.push_back(command);
    }

    void register_command(std::string && name, std::string && help, Command::Callback && command) {
        m_commands.emplace_back(std::move(name), std::move(help), std::move(command));
    }

    void interpret(std::string_view view);

private:

    std::vector<Command> m_commands;

};

void Shell::interpret(std::string_view view) {

    auto const args = [&view](){
        auto args = std::vector<std::string_view>{};
    
        auto split_view = view | std::views::split(' ') | std::views::filter(
            [](auto && r) { return !r.empty(); }
        );
        for (auto&& part : split_view) {
            args.emplace_back(part.begin(), part.end());
        }

        return args;
    }();

    if (args.empty()) {
        return;
    }

    auto const command_name = args[0];

    auto const itr = std::find_if(m_commands.begin(), m_commands.end(),
        [&](auto const & command) { return command.name == command_name;}
    );

    if (itr == m_commands.end()) {
        std::cout << std::format("Command [{}] not found\r\n", command_name);
        return;
    }

    itr->callback(args);
}

class Console {
public:

    void read() {
        m_line = " a";
    }

    std::string_view line() const {
        return {m_line.data(), m_line.size()};
    }

    std::string m_line;
};


int main(int argc, char const *argv[]) {

    auto shell = Shell{};
    auto console = Console{};

    auto a = [&](auto){
        return 0;
    };

    shell.register_command("a", "", a);
    
    {
        console.read();
        auto line = console.line();
        shell.interpret(line);

    }
    return EXIT_SUCCESS;
}
