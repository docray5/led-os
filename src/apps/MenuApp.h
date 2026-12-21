#pragma once

#include "apps/PixelApp.h"
#include "core/Types.h"
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>
#include <cmath>
#include <algorithm>

class MenuApp : public PixelApp {
    private:
        std::function<void(std::size_t appIndex)> onLaunch_;
        std::size_t selectedApp_ = 0;
        float t_ = 0.0f;
        const std::vector<std::unique_ptr<PixelApp>>& apps_;

        static constexpr const char* arrowMask[5] = {
            "....#...",
            ".....#..",
            "#######.",
            ".....#..",
            "....#...",
        };

        void drawArrow(Canvas& canvas, int originX = 0, int originY = 1) {
            for (int y = 0; y < 5; ++y) {
                const int py = originY + y;
                if (py < 0 || py >= Canvas::height) continue;

                for (int x = 0; x < 8; ++x) {
                    if (arrowMask[y][x] != '#') continue;

                    const int px = originX + x;
                    if (px < 0 || px >= Canvas::width) continue;

                    const float phase = t_ * 5.0f - static_cast<float>(x) * 0.85f;
                    const float wave  = std::sin(phase) * 0.5f + 0.5f;
                    const float glow  = std::pow(wave, 2.0f);

                    const uint8_t r = static_cast<uint8_t>(std::min(255.0f, 80.0f  + glow * 175.0f));
                    const uint8_t g = static_cast<uint8_t>(std::min(255.0f, 170.0f + glow * 85.0f));
                    const uint8_t b = static_cast<uint8_t>(std::min(255.0f, 255.0f));

                    canvas.setPixel(px, py, {r, g, b});
                }
            }
        }

        void drawMenu(Canvas &canvas) {
            drawArrow(canvas);
        }

        void selectApp(std::size_t index) {
            if (index > apps_.size()) return;
            selectedApp_ = index;
            // run a transition animation
        }


    public:
        explicit MenuApp(std::function<void(std::size_t appIndex)> onLaunch, const std::vector<std::unique_ptr<PixelApp>>& apps) : onLaunch_(std::move(onLaunch)), apps_(apps) {}

        bool onKey(Key key) override {
            bool handled = false;
            if (key == Key::Space) {
                if (selectedApp_ == 0) selectApp(selectedApp_ + 1);
                else onLaunch_(selectedApp_-1);
                handled = true;
            }
            if (key == Key::Right) {
                selectApp(selectedApp_ + 1);
                handled = true;
            }
            if (key == Key::Left && selectedApp_ > 0) {
                selectApp(selectedApp_ - 1);
                handled = true;
            }
            return handled;
        }

        void update(float dt) override {
            t_ += dt;
        }

        void render(Canvas& canvas) override {
            if (selectedApp_ == 0) {
                drawMenu(canvas);
            } else {
                apps_[selectedApp_-1]->drawIcon(canvas, t_);
            }
        }

        void drawIcon(Canvas& canvas, float t) const override {
            (void)canvas;
            (void)t;
        }
};
