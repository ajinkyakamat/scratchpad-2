#include <cctype>
#include <clocale>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>


int main(int argc, char** argv) {

    // if (argc != 2) {
    //     std::cout << "Usage: wc [filepath]" << std::endl;
    //     return EXIT_FAILURE;
    // }

    auto file = std::ifstream("test.txt"); //(argv[1]); //

    auto bytes_count = std::size_t{};
    auto word_count = std::size_t{};

    auto was_space = true;
    auto multi_count = std::size_t{};

    auto line_count = std::size_t{};

    for(auto ch = char{}; file.get(ch); ){
        ++bytes_count;

        auto const is_space = std::isspace(ch);
        if(is_space && not was_space) {
            ++word_count;
        }
        was_space = is_space;

        line_count += ch == '\n';

        if (ch >= 0) {
            ++multi_count;
        }
    }

    std::cout << "\t" << multi_count << "\t" << line_count << "\t" << word_count << "\t" << bytes_count << std::endl;

    return EXIT_SUCCESS;
}