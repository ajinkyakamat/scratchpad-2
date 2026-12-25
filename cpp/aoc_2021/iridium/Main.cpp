// Source - https://codereview.stackexchange.com/q/294784
// Posted by user288534
// Retrieved 2026-06-18, License - CC BY-SA 4.0

#include <array>
#include <Files.hpp>
#include <iterator>

class File {
public:

    void load();

private:


};

int main() {

    Iridium::File opened_file("<path>");
    opened_file.Hexdump();
}
