#pragma once

#include "PixelApp.h"
#include <algorithm>
#include <cmath>

class DemoApp : public PixelApp {
public:
    void onKey(Key key) override {
        if (key == Key::Up)    py = std::max(0, py - 1);
        if (key == Key::Down)  py = std::min(7, py + 1);
        if (key == Key::Left)  px = std::max(0, px - 1);
        if (key == Key::Right) px = std::min(7, px + 1);
    }

    void update(float dt) override {
        t += dt;
    }

    void render(Canvas& canvas) override {
        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                float v = t * 2.0f + x * 0.45f + y * 0.45f;
                uint8_t r = static_cast<uint8_t>((std::sin(v)        * 0.5f + 0.5f) * 160);
                uint8_t g = static_cast<uint8_t>((std::sin(v + 2.1f) * 0.5f + 0.5f) * 160);
                uint8_t b = static_cast<uint8_t>((std::sin(v + 4.2f) * 0.5f + 0.5f) * 160);
                canvas.setPixel(x, y, {r, g, b});
            }
        }
        canvas.setPixel(px, py, {255, 255, 255});
    }

private:
    float t = 0.0f;
    int px = 3, py = 3;
};

