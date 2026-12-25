#pragma once

#include "core/Canvas.h"
#include "core/Graphics.h"
#include <algorithm>
#include <cmath>

class BootAnimation {
public:
    static constexpr float kDuration = 2.15f;

    void start() {
        elapsed_ = 0.0f;
        active_ = true;
    }

    void skip() {
        elapsed_ = kDuration;
        active_ = false;
    }

    bool isActive() const {
        return active_;
    }

    void update(float dt) {
        if (!active_) return;
        elapsed_ += dt;
        if (elapsed_ >= kDuration) {
            elapsed_ = kDuration;
            active_ = false;
        }
    }

    void render(Canvas& canvas) const {
        if (elapsed_ < 0.45f) {
            const float p = elapsed_ / 0.45f;
            const float ringR = Graphics::easeOutCubic(p) * 5.2f;
            const float fade = 1.0f - p * 0.25f;

            for (int y = 0; y < Canvas::height; ++y) {
                for (int x = 0; x < Canvas::width; ++x) {
                    const float d = std::hypot(static_cast<float>(x) - 3.5f,
                                               static_cast<float>(y) - 3.5f);

                    const float ring = std::exp(-std::pow((d - ringR) / 0.85f, 2.0f));
                    const float core = std::exp(-d * d * 0.9f) * (1.0f - p * 0.65f);
                    const float glow = std::clamp(ring * 0.95f + core, 0.0f, 1.0f) * fade;

                    const Rgb c = Graphics::lerpColor({30, 175, 255}, {255, 255, 255}, glow * glow);
                    canvas.setPixel(x, y, Graphics::scaleColor(c, glow));
                }
            }
            return;
        }

        if (elapsed_ < 1.15f) {
            const float p = (elapsed_ - 0.45f) / 0.70f;
            const float front = -2.0f + p * 18.5f;

            for (int y = 0; y < Canvas::height; ++y) {
                for (int x = 0; x < Canvas::width; ++x) {
                    const float diag = static_cast<float>(x + y);
                    const float distBehind = front - diag;

                    if (distBehind < -1.0f) continue;

                    if (distBehind < 0.0f) {
                        const float lead = 1.0f + distBehind;
                        canvas.setPixel(x, y, Graphics::scaleColor({220, 245, 255}, lead * lead));
                    } else if (distBehind < 1.3f) {
                        const float crest = 1.0f - (distBehind / 1.3f);
                        const Rgb spec = Graphics::hsvToRgb(diag * 24.0f + p * 140.0f, 0.92f, 1.0f);
                        canvas.setPixel(x, y, Graphics::lerpColor(spec, {255, 255, 255}, crest * 0.85f));
                    } else {
                        const float trail = std::exp(-(distBehind - 1.3f) * 0.36f);
                        const Rgb spec = Graphics::hsvToRgb(diag * 24.0f + p * 140.0f, 0.90f, 0.95f);
                        const Rgb settled{3, 7, 20};
                        canvas.setPixel(x, y, Graphics::lerpColor(settled, spec, trail));
                    }
                }
            }
            return;
        }

        const float p = std::clamp((elapsed_ - 1.15f) / (kDuration - 1.15f), 0.0f, 1.0f);
        const float reveal = Graphics::easeOutCubic(std::min(1.0f, p * 2.2f));

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, {3, 7, 20});
            }
        }

        Graphics::drawText(canvas, "OS", 0, 1, [this, reveal](int x, int y) {
            const float shimmer = 0.5f + 0.5f * std::sin(elapsed_ * 7.5f - static_cast<float>(x) * 0.75f + static_cast<float>(y) * 0.25f);
            const Rgb c = Graphics::lerpColor({40, 185, 255}, {235, 250, 255}, shimmer * 0.8f);
            return Graphics::scaleColor(c, reveal);
        }, 2);

        const float barFill = Graphics::easeOutCubic(p) * static_cast<float>(Canvas::width);
        const int fullCols = static_cast<int>(std::floor(barFill));
        const float frac = barFill - static_cast<float>(fullCols);

        for (int x = 0; x < Canvas::width; ++x) {
            const Rgb barHue = Graphics::hsvToRgb(185.0f + static_cast<float>(x) * 14.0f, 0.85f, 1.0f);
            if (x < fullCols) {
                canvas.setPixel(x, 7, barHue);
            } else if (x == fullCols && frac > 0.01f) {
                canvas.setPixel(x, 7, Graphics::lerpColor({3, 7, 20}, barHue, frac));
            }
        }
    }

private:
    float elapsed_ = 0.0f;
    bool active_ = false;
};

