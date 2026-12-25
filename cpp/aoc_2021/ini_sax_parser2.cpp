#include <iterator>

using InputIterator = std::istream_iterator<char>;

bool parse_ini(InputIterator begin) {

}

int main(int argc, char ** argv) {

    // auto sss = InputStream{};
    // sss.open();
    auto f = std::ifstream("/home/ajinkya/src/scratchpad/cpp/test.ini");
    f.unsetf(std::ios_base::skipws);
    auto sss = std::istreambuf_iterator<char>(f);
    std::cout << (parse_ini(sss) ? "Parsed\r\n" : "Failed\r\n") << std::endl;

    compose_ini(std::cout, g_config);
}

