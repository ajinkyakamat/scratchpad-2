// Source - https://codereview.stackexchange.com/q/302691
// Posted by marek, modified by community. See post 'Timeline' for change history
// Retrieved 2026-07-24, License - CC BY-SA 4.0

#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <algorithm>
#include <cstdint>

template <typename T>
std::istream& raw_read(std::istream& is, T& val, size_t size = sizeof(T)) {
    return is.read(reinterpret_cast<char*>(&val), size);
}
template <typename T>
std::ostream& raw_write(std::ostream& os, const T& val, size_t size = sizeof(T)) {
    return os.write(reinterpret_cast<const char*>(&val), size);
}
template <typename T>
struct mat {
    int rows_, cols_;
    std::vector<T> data_;
    mat(int rows = 0, int cols = 0) : rows_(rows), cols_(cols), data_(rows * cols) {}
    T& operator()(int r, int c) { return data_[r * cols_ + c]; }
    const T& operator()(int r, int c) const { return data_[r * cols_ + c]; }
};
class bitreader {
    uint8_t buffer_ = 0;
    size_t n_ = 0;
    std::istream& is_;
public:
    bitreader(std::istream& is) : is_(is) {}
    int readbit() {
        if (n_ == 0) {
            buffer_ = is_.get();
            n_ = 8;
        }
        --n_;
        return (buffer_ >> n_) & 1;
    }
};

struct table_entry { uint16_t run; uint8_t len; uint16_t code; };
const table_entry white_table[] = {
    {0, 8, 0b00110101}, {1, 6, 0b000111}, {2, 4, 0b0111}, {3, 4, 0b1000},
    {4, 4, 0b1011}, {5, 4, 0b1100}, {6, 4, 0b1110}, {7, 4, 0b1111},
    ....
};
const table_entry black_table[] = {
    {0, 10, 0b0000110111}, {1, 3, 0b010}, {2, 2, 0b11}, {3, 2, 0b10},
    {4, 3, 0b011}, {5, 4, 0b0011}, {6, 4, 0b0010}, {7, 5, 0b00011},
    {8, 6, 0b000101}, {9, 6, 0b000100}, {10, 7, 0b0000100}, {11, 7, 0b0000101},
1110}, {2560, 12, 0b000000011111}
...
};

int read_run(bitreader& br, const std::map<std::pair<int, uint32_t>, int>& tab) {
    int total = 0;
    while (true) {
        uint32_t code = 0;
        int len = 0, run = -1;
        while (run < 0) {
            code = (code << 1) | br.readbit();
            ++len;
            auto it = tab.find({ len, code });
            if (it != tab.end()) { run = it->second; }
            if (len > 14) { return -1; }
        }
        total += run;
        if (run < 64) { return total; }
    }
}

int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cout << "SYNTAX: g4_decomp <input_filename.g4> <output_filename.pam>\n";
        return 1;
    }
    std::ifstream is(argv[1], std::ios::binary);
    if (!is) { std::cout << "Error opening input file\n"; return 1; }
    std::ofstream os(argv[2], std::ios::binary);
    if (!os) { std::cout << "Error opening output file\n"; return 1; }

    char id[2];
    raw_read(is, id);
    if (id[0] != 'G' || id[1] != '4') { std::cout << "NOT A G4 FILE\n"; return 1; }
    uint16_t width, height;
    raw_read(is, width);
    raw_read(is, height);
    width = (width >> 8) | (width << 8);
    height = (height >> 8) | (height << 8);

    std::map<std::pair<int, uint32_t>, int> wtab, btab;
    for (const auto& e : white_table) { wtab[{ e.len, e.code }] = e.run; }
    for (const auto& e : black_table) { btab[{ e.len, e.code }] = e.run; }

    mat<uint8_t> img(height + 1, width + 1);
    for (int r = 0; r < img.rows_; ++r)
        for (int c = 0; c < img.cols_; ++c)
            img(r, c) = 255;

    bitreader br(is);
    for (int r = 1; r <= height; ++r) {
        uint8_t color = 255;
        int a0 = 0;
        while (a0 <= width) {
            int b1 = a0 + 1;
            while (b1 <= width && !(img(r - 1, b1) != img(r - 1, b1 - 1) && img(r - 1, b1) != color)) ++b1;
            int b2 = b1 + 1;
            while (b2 <= width && img(r - 1, b2) == img(r - 1, b2 - 1)) ++b2;

            if (br.readbit()) {
                for (int c = std::max(a0, 1); c < b1; ++c) img(r, c) = color;
                color = 255 - color;
                a0 = b1;
            }
            else if (br.readbit()) {
                int a1 = br.readbit() ? b1 + 1 : b1 - 1;
                for (int c = std::max(a0, 1); c < a1; ++c) img(r, c) = color;
                color = 255 - color;
                a0 = a1;
            }
            else if (br.readbit()) {
                int run1 = read_run(br, color == 255 ? wtab : btab);
                int run2 = read_run(br, color == 255 ? btab : wtab);
                int a1 = a0 + run1 + (a0 == 0 ? 1 : 0);
                int a2 = a1 + run2;
                for (int c = std::max(a0, 1); c < a1 && c <= width; ++c) img(r, c) = color;
                for (int c = std::max(a1, 1); c < a2 && c <= width; ++c) img(r, c) = 255 - color;
                a0 = a2;
            }
            else if (br.readbit()) {
                for (int c = std::max(a0, 1); c < b2; ++c) img(r, c) = color;
                a0 = b2;
            }
            else if (br.readbit()) {
                int a1 = br.readbit() ? b1 + 2 : b1 - 2;
                for (int c = std::max(a0, 1); c < a1; ++c) img(r, c) = color;
                color = 255 - color;
                a0 = a1;
            }
            else if (br.readbit()) {
                int a1 = br.readbit() ? b1 + 3 : b1 - 3;
                for (int c = std::max(a0, 1); c < a1; ++c) img(r, c) = color;
                color = 255 - color;
                a0 = a1;
            }
            else {
                break;
            }
        }
    }

    os << "P7\nWIDTH " << width << "\nHEIGHT " << height << "\n";
    os << "DEPTH 1\nMAXVAL 255\nTUPLTYPE GRAYSCALE\n";
    os << "ENDHDR\n";
    for (int r = 1; r < img.rows_; ++r)
        os.write(reinterpret_cast<const char*>(&img(r, 1)), width);
    return 0;
}
