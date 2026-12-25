#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <utility>
#include <vector>

using NodeIndex = std::size_t;

struct Node {
    std::string name;
    std::vector<NodeIndex> adjecent_node_index;
};

using Graph = std::vector<Node>;

struct Problem {
    Graph graph;
    NodeIndex start;
    NodeIndex end;
};

Problem load_problem(std::filesystem::path path) {

    auto name_to_index = std::unordered_map<std::string, NodeIndex>{};
    auto nodes = std::vector<Node>{};

    auto start_index = NodeIndex{};
    auto end_index = NodeIndex{};

    auto file = std::ifstream{path};
    if(!file.is_open()) {
        throw std::runtime_error(std::format("Could not open file: {}", path.c_str()));
    }

    auto add_node = [&](std::string name) {
        auto [itr, added] = name_to_index.try_emplace(name, 0);
        if(added) {
            itr->second = nodes.size();
            nodes.emplace_back(std::move(name), std::vector<NodeIndex>{});
        }

        return itr->second;
    };

    auto line = std::string{};
    while(std::getline(file, line)) {
        auto const seperator_position = line.find('-');
        
        auto node1_name = line.substr(0, seperator_position);
        auto node2_name = line.substr(seperator_position + 1);
        
        auto const node1_index = add_node(std::move(node1_name));
        auto const node2_index = add_node(std::move(node2_name));

        if(node1_name == "start") {
            start_index = node1_index;
        } else if(node1_name == "end") {
            end_index = node1_index;
        }

        if(node2_name == "start") {
            start_index = node2_index;
        } else if(node2_name == "end") {
            end_index = node2_index;
        }

        nodes[node1_index].adjecent_node_index.push_back(node2_index);
        nodes[node2_index].adjecent_node_index.push_back(node1_index);

    }

    return {nodes, start_index, end_index};
}

int main(int argc, char** argv) {
    auto const [graph, start_index, end_index] = load_problem("/home/ajinkya/src/scratchpad/cpp/aoc_2021/day12.txt");

}