#include "../sobel_filter.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Expected image width and height.\n";
        return 1;
    }
    const unsigned long width = std::strtoul(argv[1], 0, 10);
    const unsigned long height = std::strtoul(argv[2], 0, 10);
    if (width == 0 || width > SOBEL_MAX_WIDTH || height == 0) {
        std::cerr << "Invalid image dimensions.\n";
        return 1;
    }

#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) == -1 ||
        _setmode(_fileno(stdout), _O_BINARY) == -1) {
        std::cerr << "Could not set binary mode.\n";
        return 1;
    }
#endif

    hls::stream<axis_pixel_t> input;
    hls::stream<axis_pixel_t> output;
    for (unsigned long y = 0; y < height; ++y) {
        for (unsigned long x = 0; x < width; ++x) {
            unsigned char rgb[3];
            if (!std::cin.read(reinterpret_cast<char*>(rgb), 3)) {
                std::cerr << "Incomplete image data.\n";
                return 1;
            }
            axis_pixel_t pixel = {};
            pixel.data = (static_cast<unsigned int>(rgb[0]) << 16) |
                         (static_cast<unsigned int>(rgb[1]) << 8) | rgb[2];
            pixel.keep = 7;
            pixel.strb = 7;
            pixel.user = x == 0 && y == 0;
            pixel.last = x == width - 1;
            input.write(pixel);
        }
    }

    sobel_filter(input, output);

    for (unsigned long y = 0; y < height; ++y) {
        for (unsigned long x = 0; x < width; ++x) {
            if (output.empty()) {
                std::cerr << "Filter produced fewer pixels than expected.\n";
                return 1;
            }
            axis_pixel_t pixel = output.read();
            if (pixel.user != (x == 0 && y == 0) ||
                pixel.last != (x == width - 1)) {
                std::cerr << "Filter changed an AXI frame or line marker.\n";
                return 1;
            }
            unsigned char rgb[3] = {
                static_cast<unsigned char>(pixel.data.range(23, 16).to_uint()),
                static_cast<unsigned char>(pixel.data.range(15, 8).to_uint()),
                static_cast<unsigned char>(pixel.data.range(7, 0).to_uint())
            };
            if (!std::cout.write(reinterpret_cast<const char*>(rgb), 3)) {
                std::cerr << "Could not write output image data.\n";
                return 1;
            }
        }
    }
    if (!output.empty()) {
        std::cerr << "Filter produced more pixels than expected.\n";
        return 1;
    }
    return 0;
}
