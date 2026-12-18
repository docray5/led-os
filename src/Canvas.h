#pragma once

#include <array>
#include <cstdint>

struct Rgb {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

class Canvas {
    static constexpr int width  = 8;
    static constexpr int height = 8;
    static constexpr int pixelsCount = width * height;

    private:
        std::array<Rgb, pixelsCount> pixels;

    public:
        void clear(Rgb color = {0, 0, 0});
        void setPixel(int x, int y, Rgb color);
        Rgb getPixel(int x, int y) const;
};

