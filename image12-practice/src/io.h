#pragma once
#include <windows.h>
#include <filesystem>
#include <vector>
#include <iostream>
#include <string>
#include <stdexcept>

namespace fs = std::filesystem;
using Pixel = unsigned short;
struct Image {
    unsigned width, height;
    std::vector<Pixel> pixels;
};
struct Order { fs::path input, output; };

#ifdef CourseIO_EXPORTS
#define COURSE_API __declspec(dllexport)
#else
#define COURSE_API __declspec(dllimport)
#endif
COURSE_API Order readOrder(const fs::path& file, bool encode);
COURSE_API void writeOrder(const fs::path& file, const Order& order, bool encode);
COURSE_API Image readImage(const fs::path& file);
COURSE_API void writeImage(const fs::path& file, const Image& image);

inline int run(int argc, wchar_t** argv, bool encode, void (*convert)(const Order&)) {
    if (argc != 2) {
        std::cerr << "Usage: " << (encode ? "Practice6" : "Practice7") << ".exe order.xml\n";
        return 2;
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1;
    int status = 0;
    try {
        auto order = readOrder(fs::absolute(argv[1]), encode);
        if (!fs::is_regular_file(order.input)) throw std::runtime_error("Missing input file");
        if (fs::exists(order.output) && (fs::equivalent(order.input, order.output) ||
            fs::equivalent(argv[1], order.output))) throw std::runtime_error("Unsafe output path");
        fs::create_directories(order.output.parent_path());
        convert(order);
        std::cout << fs::file_size(order.output) << " bytes written\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        status = 1;
    }
    CoUninitialize();
    return status;
}
