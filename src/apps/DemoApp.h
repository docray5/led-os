#pragma once

#include "PixelApp.h"
#include <algorithm>
#include <cmath>

class DemoApp : public PixelApp {
public:
    bool onKey(Key key) override {
        bool handled = false;
        if (key == Key::Up) {
            py = std::max(0, py - 1);
            handled = true;
        }
        if (key == Key::Down) {
            py = std::min(7, py + 1);
            handled = true;
        }
        if (key == Key::Left) {
            px = std::max(0, px - 1);
            handled = true;
        }
        if (key == Key::Right) {
            px = std::min(7, px + 1);
            handled = true;
        }
        return handled;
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


    void drawIcon(Canvas& canvas, float t) const override {
        static constexpr const char* kGlyphA[5] = {
            ".#.",
            "#.#",
            "###",
            "#.#",
            "#.#",
        };

        static constexpr const char* kGlyphP[5] = {
            "##.",
            "#.#",
            "##.",
            "#..",
            "#..",
        };

        constexpr int glyphW = 3;
        constexpr int glyphH = 5;
        constexpr int gap = 1;
        const int totalW = glyphW * 2 + gap;
        const int originX = (Canvas::width - totalW) / 2;
        const int originY = (Canvas::height - glyphH) / 2;

        for (int y = 0; y < glyphH; ++y) {
            const int py = originY + y;
            if (py < 0 || py >= Canvas::height) continue;

            for (int x = 0; x < totalW; ++x) {
                char cell = '.';
                if (x < glyphW) {
                    cell = kGlyphA[y][x];
                } else if (x >= glyphW + gap) {
                    cell = kGlyphP[y][x - (glyphW + gap)];
                }
                if (cell != '#') continue;

                const int px = originX + x;
                if (px < 0 || px >= Canvas::width) continue;

                const float wave = std::sin(t * 3.0f - static_cast<float>(x) * 0.6f) * 0.5f + 0.5f;
                const uint8_t r = static_cast<uint8_t>(std::min(255.0f, 120.0f + wave * 135.0f));
                const uint8_t g = static_cast<uint8_t>(std::min(255.0f, 190.0f + wave * 65.0f));
                const uint8_t b = 255;

                canvas.setPixel(px, py, {r, g, b});
            }
        }
    }

private:
    float t = 0.0f;
    int px = 3, py = 3;
};

