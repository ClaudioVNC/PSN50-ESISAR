#include "sobel_filter.hpp"

#include <cstdlib>
#include <iostream>

namespace {
const int width = 8;
const int height = 6;
const int frames = 4;

unsigned int pixel_value(int frame, int x, int y) {
    if (frame == 0) {
        return 0;
    }
    if (frame == 1) {
        return x < 4 ? 0 : 0xFFFFFF;
    }
    if (frame == 2) {
        return y < 3 ? 0 : 0xFFFFFF;
    }
    const unsigned int r = (x * 37 + y * 13) & 255;
    const unsigned int g = (x * 11 + y * 53) & 255;
    const unsigned int b = (x * 71 + y * 19) & 255;
    return (r << 16) | (g << 8) | b;
}

int gray(int frame, int x, int y) {
    const unsigned int pixel = pixel_value(frame, x, y);
    const unsigned int r = (pixel >> 16) & 255;
    const unsigned int g = (pixel >> 8) & 255;
    const unsigned int b = pixel & 255;
    return (77 * r + 150 * g + 29 * b + 128) >> 8;
}

unsigned int expected_pixel(int frame, int x, int y) {
    if (x < 2 || y < 2) {
        return 0;
    }
    const int gx =
        -gray(frame, x - 2, y - 2) + gray(frame, x, y - 2)
        - 2 * gray(frame, x - 2, y - 1) + 2 * gray(frame, x, y - 1)
        - gray(frame, x - 2, y) + gray(frame, x, y);
    const int gy =
        -gray(frame, x - 2, y - 2) - 2 * gray(frame, x - 1, y - 2)
        - gray(frame, x, y - 2) + gray(frame, x - 2, y)
        + 2 * gray(frame, x - 1, y) + gray(frame, x, y);
    return std::abs(gx) + std::abs(gy) >= SOBEL_EDGE_THRESHOLD ? 0xFFFFFF : 0;
}
}

int main() {
    hls::stream<axis_pixel_t> input;
    hls::stream<axis_pixel_t> output;

    for (int frame = 0; frame < frames; ++frame) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                axis_pixel_t pixel = {};
                pixel.data = pixel_value(frame, x, y);
                pixel.user = x == 0 && y == 0;
                pixel.last = x == width - 1;
                pixel.keep = 7;
                pixel.strb = 7;
                pixel.id = (x + y) % 2;
                pixel.dest = frame % 2;
                input.write(pixel);
            }
        }
    }

    sobel_filter(input, output);

    for (int frame = 0; frame < frames; ++frame) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (output.empty()) {
                    std::cerr << "FAIL: missing output pixel at frame " << frame
                              << ", x=" << x << ", y=" << y << '\n';
                    return 1;
                }
                const axis_pixel_t pixel = output.read();
                if (pixel.data != expected_pixel(frame, x, y) ||
                    pixel.user != (x == 0 && y == 0) ||
                    pixel.last != (x == width - 1) ||
                    pixel.keep != 7 || pixel.strb != 7 ||
                    pixel.id != (x + y) % 2 || pixel.dest != frame % 2) {
                    std::cerr << "FAIL: unexpected pixel or AXI signals at frame "
                              << frame << ", x=" << x << ", y=" << y
                              << "; data=" << pixel.data.to_uint()
                              << ", expected=" << expected_pixel(frame, x, y) << '\n';
                    return 1;
                }
            }
        }
    }
    if (!output.empty()) {
        std::cerr << "FAIL: unexpected extra output pixels\n";
        return 1;
    }
    std::cout << "PASS: Sobel C simulation, " << frames
              << " frames and AXI sidebands verified.\n";
    return 0;
}
