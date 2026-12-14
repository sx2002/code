#include "io.h"
#include <fstream>

void encode(const Order& order) {
    auto image = readImage(order.input);
    const auto& pixels = image.pixels;
    if (pixels.size() % 2) throw std::runtime_error("Expected pixel pairs");
    std::vector<unsigned char> packed(pixels.size() / 2 * 3);
    for (size_t i = 0, j = 0; i < pixels.size(); i += 2) {
        Pixel a = pixels[i], b = pixels[i + 1];
        if (a > 4095 || b > 4095) throw std::runtime_error("Pixel exceeds 12 bits");
        // ABC DEF -> AB CD EF
        packed[j++] = static_cast<unsigned char>(a >> 4);
        packed[j++] = static_cast<unsigned char>(((a & 15) << 4) | (b >> 8));
        packed[j++] = static_cast<unsigned char>(b & 255);
    }
    std::ofstream out(order.output, std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.write(reinterpret_cast<const char*>(packed.data()), packed.size());
    out.close();
    std::cout << image.width << " x " << image.height << ", ";
}

int wmain(int argc, wchar_t** argv) { return run(argc, argv, true, encode); }
