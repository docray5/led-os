#pragma once

#include "apps/PixelApp.h"
#include "core/Types.h"
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>
#include "core/Graphics.h"

class MenuApp : public PixelApp {
    private:
        std::function<void(std::size_t appIndex)> onLaunch_;
        std::size_t selectedApp_ = 0; // 0 = menu, other is apps
        std::size_t prevApp_ = 0;
        float slideProgress_ = 1.0f; // 1.0f = idle
        int slideDir_ = 1;
        float t_ = 0.0f;
        const std::vector<std::unique_ptr<PixelApp>>& apps_;

        static constexpr const float slideDuration = 0.25f;

        static constexpr const char* arrowMask[5] = {
            "....#...",
            ".....#..",
            "#######.",
            ".....#..",
            "....#...",
        };

        void drawArrow(Canvas& canvas, int originX = 0, int originY = 1) const {
            Graphics::drawMask(canvas, arrowMask, originX, originY, [this](int x, int /*y*/) {
                const float phase = t_ * 5.0f - static_cast<float>(x) * 0.85f;
                const float wave  = std::sin(phase) * 0.5f + 0.5f;
                const float glow  = wave * wave;

                return Graphics::lerpColor({80, 170, 255}, {255, 255, 255}, glow);
            });
        }

        void drawMenu(Canvas &canvas) const {
            drawArrow(canvas);
        }

        void drawSlot(std::size_t slot, Canvas& canvas) const {
            if (slot == 0) {
                drawMenu(canvas);
            } else {
                apps_[slot - 1]->drawIcon(canvas, t_);
            }
        }

        void selectApp(std::size_t index) {
            if (index > apps_.size() || index == selectedApp_) return;

            prevApp_ = selectedApp_;
            slideDir_ = (index > selectedApp_) ? 1 : -1;
            selectedApp_ = index;
            slideProgress_ = 0.0f;
        }


    public:
        explicit MenuApp(std::function<void(std::size_t appIndex)> onLaunch,
                const std::vector<std::unique_ptr<PixelApp>>& apps)
            : onLaunch_(std::move(onLaunch)), apps_(apps) {}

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
            if (slideProgress_ < 1.0f) {
                slideProgress_ = std::min(1.0f, slideProgress_ + dt / slideDuration);
            }
        }

        void render(Canvas& canvas) override {
            if (slideProgress_ >= 1.0f) {
                drawSlot(selectedApp_, canvas);
                return;
            }

            // Render both slots off-screen (Canvas is only 192 bytes on the stack)
            Canvas from;
            Canvas to;
            drawSlot(prevApp_, from);
            drawSlot(selectedApp_, to);

            const float shift = Graphics::easeOutCubic(slideProgress_) * static_cast<float>(Canvas::width);

            // Build a 16-pixel-wide virtual strip: [ left (0..7) | right (8..15) ]
            const Canvas& left  = (slideDir_ > 0) ? from : to;
            const Canvas& right = (slideDir_ > 0) ? to   : from;
            const float offset  = (slideDir_ > 0)
                ? shift
                : static_cast<float>(Canvas::width) - shift;

            auto sampleStrip = [&](int stripX, int y) -> Rgb {
                if (stripX < 0 || stripX >= Canvas::width * 2) return {0, 0, 0};
                return (stripX < Canvas::width)
                    ? left.getPixel(stripX, y)
                    : right.getPixel(stripX - Canvas::width, y);
            };

            for (int y = 0; y < Canvas::height; ++y) {
                for (int x = 0; x < Canvas::width; ++x) {
                    const float sx   = static_cast<float>(x) + offset;
                    const int x0     = static_cast<int>(std::floor(sx));
                    const float frac = sx - static_cast<float>(x0);

                    const Rgb c0 = sampleStrip(x0, y);
                    const Rgb c1 = sampleStrip(x0 + 1, y);
                    canvas.setPixel(x, y, Graphics::lerpColor(c0, c1, frac));
                }
            }
        }

        void drawIcon(Canvas& /*canvas*/, float /*t*/) const override { }
};
