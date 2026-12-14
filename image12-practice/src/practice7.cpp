#include "io.h"
#include <fstream>

void decode(const Order& order) {
    constexpr unsigned width = 1000, height = 1000;
    constexpr size_t count = width * height;
    std::vector<unsigned char> packed(count / 2 * 3);
    if (fs::file_size(order.input) != packed.size())
        throw std::runtime_error("Expected 1500000 bytes for 1000 x 1000 pixels");
    std::ifstream in(order.input, std::ios::binary);
    in.exceptions(std::ios::badbit | std::ios::failbit);
    in.read(reinterpret_cast<char*>(packed.data()), packed.size());
    Image image{width, height, std::vector<Pixel>(count)};
    for (size_t i = 0, j = 0; i < count; i += 2, j += 3) {
        const auto* p = packed.data() + j;
        image.pixels[i] = Pixel((p[0] << 4) | (p[1] >> 4));
        image.pixels[i + 1] = Pixel(((p[1] & 15) << 8) | p[2]);
    }
    writeImage(order.output, image);
    std::cout << width << " x " << height << ", ";
}

int wmain(int argc, wchar_t** argv) { return run(argc, argv, false, decode); }
