#include "Canvas.h"
#include <cstddef>

void Canvas::clear(Rgb color) {
    pixels_.fill(color);
}

void Canvas::setPixel(int x, int y, Rgb color) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }
    pixels_[static_cast<std::size_t>(y * width + x)] = color;
}

Rgb Canvas::getPixel(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return {0, 0, 0};
    }
    return pixels_[static_cast<std::size_t>(y * width + x)];
}

