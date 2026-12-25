#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numbers>

class BrightnessApp : public PixelApp {
private:
    std::function<void(uint8_t)> onBrightnessChange_;
    uint8_t maxValue_ = 100;
    uint8_t minValue_ = 5;

    int percent_ = 80;          // 5..100
    float displayLevel_ = 0.8f; // Smoothly animated 0..1 bar height
    float pulseTimer_ = 0.0f;
    float t_ = 0.0f;

    void applyBrightness() {
        const float frac = static_cast<float>(percent_) / 100.0f;
        const int raw = static_cast<int>(std::round(frac * static_cast<float>(maxValue_)));
        const uint8_t clamped = static_cast<uint8_t>(
            std::clamp(raw, static_cast<int>(minValue_), static_cast<int>(maxValue_)));
        if (onBrightnessChange_) {
            onBrightnessChange_(clamped);
        }
        pulseTimer_ = 0.35f;
    }

    void stepPercent(int delta) {
        const int next = std::clamp(percent_ + delta, 5, 100);
        if (next != percent_) {
            percent_ = next;
            applyBrightness();
        } else {
            pulseTimer_ = 0.25f;
        }
    }

    void cyclePreset() {
        static constexpr int kPresets[] = {15, 40, 70, 100};
        for (int p : kPresets) {
            if (percent_ < p) {
                percent_ = p;
                applyBrightness();
                return;
            }
        }
        percent_ = kPresets[0];
        applyBrightness();
    }

public:
    explicit BrightnessApp(std::function<void(uint8_t)> onBrightnessChange,
                           uint8_t initialValue = 80,
                           uint8_t maxValue = 100,
                           uint8_t minValue = 5)
        : onBrightnessChange_(std::move(onBrightnessChange)),
          maxValue_(std::max<uint8_t>(1, maxValue)),
          minValue_(std::min(minValue, maxValue_)) {
        const uint8_t clamped = std::clamp(initialValue, minValue_, maxValue_);
        const int pct = static_cast<int>(std::round(
            (static_cast<float>(clamped) / static_cast<float>(maxValue_)) * 100.0f));
        percent_ = std::clamp(pct, 5, 100);
        displayLevel_ = static_cast<float>(percent_) / 100.0f;
    }

    bool onKey(Key key) override {
        if (key == Key::Up || key == Key::Right) {
            stepPercent(5);
            return true;
        }
        if (key == Key::Down || key == Key::Left) {
            stepPercent(-5);
            return true;
        }
        if (key == Key::Space) {
            cyclePreset();
            return true;
        }
        return false;
    }

    void update(float dt) override {
        t_ += dt;
        const float target = static_cast<float>(percent_) / 100.0f;
        displayLevel_ += (target - displayLevel_) * std::min(1.0f, dt * 14.0f);
        if (pulseTimer_ > 0.0f) {
            pulseTimer_ = std::max(0.0f, pulseTimer_ - dt);
        }
    }

    void render(Canvas& canvas) override {
        const float filledRows = displayLevel_ * static_cast<float>(Canvas::height);
        const float adjustFlash = pulseTimer_ / 0.35f;

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, {3, 5, 12});
            }
        }

        for (int y = 0; y < Canvas::height; ++y) {
            const float fromBottom = static_cast<float>(Canvas::height - 1 - y);
            const float fill = std::clamp(filledRows - fromBottom, 0.0f, 1.0f);
            if (fill > 0.01f) {
                const float halo = fill * (0.14f + 0.16f * displayLevel_ + 0.12f * adjustFlash);
                const Rgb glow = Graphics::lerpColor({3, 5, 12}, {255, 175, 45}, halo);
                canvas.setPixel(1, y, glow);
                canvas.setPixel(6, y, glow);
            }
        }

        for (int y = 0; y < Canvas::height; ++y) {
            const float fromBottom = static_cast<float>(Canvas::height - 1 - y);
            const float fill = std::clamp(filledRows - fromBottom, 0.0f, 1.0f);
            const float heightFrac = fromBottom / static_cast<float>(Canvas::height - 1);

            const Rgb trackBg{14, 18, 30};
            const Rgb warmFill = Graphics::lerpColor({255, 135, 20}, {255, 245, 195}, heightFrac);

            const bool nearTopEdge = (std::fabs(filledRows - (fromBottom + 0.5f)) < 0.85f);
            const Rgb activeColor = nearTopEdge
                ? Graphics::lerpColor(warmFill, {255, 255, 255}, 0.25f + 0.55f * adjustFlash)
                : warmFill;

            for (int x = 2; x <= 5; ++x) {
                const bool isCorner = ((y == 0 || y == 7) && (x == 2 || x == 5));
                const float edgeScale = isCorner ? 0.55f : 1.0f;

                Rgb c = Graphics::lerpColor(trackBg, activeColor, fill);
                if ((x == 3 || x == 4) && fill > 0.05f) {
                    c = Graphics::lerpColor(c, {255, 255, 255}, 0.16f * fill);
                }
                canvas.setPixel(x, y, Graphics::scaleColor(c, edgeScale));
            }
        }
    }

    void drawIcon(Canvas& canvas, float t) const override {
        const float corePulse = 0.82f + 0.18f * std::sin(t * 3.5f);
        const Rgb core = Graphics::lerpColor({255, 190, 30}, {255, 250, 205}, corePulse);
        canvas.setPixel(3, 3, core);
        canvas.setPixel(4, 3, core);
        canvas.setPixel(3, 4, core);
        canvas.setPixel(4, 4, core);

        const Rgb corona = Graphics::scaleColor({255, 145, 20}, 0.55f + 0.20f * corePulse);
        const int ringCoords[][2] = {
            {3, 2}, {4, 2}, {3, 5}, {4, 5},
            {2, 3}, {2, 4}, {5, 3}, {5, 4}
        };
        for (const auto& pt : ringCoords) {
            canvas.setPixel(pt[0], pt[1], corona);
        }

        const float cardGlow = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(t * 4.2f));
        const float diagGlow = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(t * 4.2f + std::numbers::pi_v<float>));

        const Rgb cardCol = Graphics::scaleColor({255, 215, 65}, cardGlow);
        canvas.setPixel(3, 1, cardCol);
        canvas.setPixel(4, 1, cardCol);
        canvas.setPixel(3, 6, cardCol);
        canvas.setPixel(4, 6, cardCol);
        canvas.setPixel(1, 3, cardCol);
        canvas.setPixel(1, 4, cardCol);
        canvas.setPixel(6, 3, cardCol);
        canvas.setPixel(6, 4, cardCol);

        const Rgb diagCol = Graphics::scaleColor({255, 170, 35}, diagGlow);
        canvas.setPixel(1, 1, diagCol);
        canvas.setPixel(6, 1, diagCol);
        canvas.setPixel(1, 6, diagCol);
        canvas.setPixel(6, 6, diagCol);
    }
};
