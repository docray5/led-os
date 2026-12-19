#pragma once

#include <array>
#include "Types.h"

class Canvas {
    public:
        static constexpr int width  = 8;
        static constexpr int height = 8;
        static constexpr int pixelsCount = width * height;

        void clear(Rgb color = {0, 0, 0});
        void setPixel(int x, int y, Rgb color);
        Rgb getPixel(int x, int y) const;

    private:
        std::array<Rgb, pixelsCount> pixels_{};

};

