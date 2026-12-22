#pragma once

#include "core/Canvas.h"
#include "core/Graphics.h"
#include <algorithm>
#include <cmath>
#include <numbers>

class Transition {
public:
    void start(const Canvas& from, float duration = 0.45f, bool reverse = false) {
        from_ = from;
        duration_ = std::max(0.05f, duration);
        reverse_ = reverse;
        progress_ = 0.0f;
    }

    void update(float dt) {
        if (!isActive()) return;
        progress_ = std::min(1.0f, progress_ + dt / duration_);
    }

    bool isActive() const {
        return progress_ < 1.0f;
    }

    void render(Canvas& out, const Canvas& to) const {
        constexpr float kStagger = 0.55f;
        constexpr float kFlipWindow = 1.0f - kStagger; // 0.45f so last pixel finishes at progress == 1.0
        constexpr float kMaxDiag = static_cast<float>((Canvas::width - 1) + (Canvas::height - 1)); // 14.0f
        constexpr float kGlintBand = 0.14f;

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const int diag = reverse_
                    ? ((Canvas::width - 1 - x) + (Canvas::height - 1 - y))
                    : (x + y);

                const float delay = (static_cast<float>(diag) / kMaxDiag) * kStagger;
                const float p = std::clamp((progress_ - delay) / kFlipWindow, 0.0f, 1.0f);

                // cos(p * pi): +1 (front/old) -> 0 (edge-on) -> -1 (back/new)
                const float c = std::cos(p * std::numbers::pi_v<float>);
                const float absC = std::abs(c);

                Rgb color = (c >= 0.0f)
                    ? Graphics::scaleColor(from_.getPixel(x, y), c)
                    : Graphics::scaleColor(to.getPixel(x, y), -c);

                // Subtle cool-white glint as the pixel passes edge-on
                if (absC < kGlintBand) {
                    const float glint = 1.0f - (absC / kGlintBand);
                    color = Graphics::lerpColor(color, {120, 150, 200}, glint * 0.65f);
                }

                out.setPixel(x, y, color);
            }
        }
    }

private:
    Canvas from_;
    float progress_ = 1.0f; // 1.0f = idle
    float duration_ = 0.45f;
    bool reverse_ = false;
};
