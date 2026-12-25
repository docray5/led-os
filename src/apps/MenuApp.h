#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <numbers>
#include <vector>

class MenuApp : public PixelApp {
private:
    enum class HomeStyle {
        WarpChevrons = 0,
        CrystalArrows,
        InfinityRibbon,
        Count
    };

    std::function<void(std::size_t appIndex)> onLaunch_;
    std::size_t selectedApp_ = 0; // 0 = Home tile, 1..N = apps_[slot - 1]
    std::size_t prevApp_ = 0;
    float slideProgress_ = 1.0f;  // 1.0f = idle
    int slideDir_ = 1;
    float t_ = 0.0f;
    float dotsTimer_ = 0.0f;
    HomeStyle homeStyle_ = HomeStyle::WarpChevrons;
    const std::vector<std::unique_ptr<PixelApp>>& apps_;

    static constexpr float kSlideDuration = 0.25f;
    static constexpr float kDotsHoldDuration = 1.25f;
    static constexpr float kDotsFadeDuration = 0.45f;

    std::size_t totalSlots() const {
        return apps_.size() + 1;
    }

    static void addGlow(Canvas& canvas, int x, int y, Rgb color, float alpha) {
        if (x < 0 || x >= Canvas::width || y < 0 || y >= Canvas::height - 1 || alpha <= 0.005f) {
            return;
        }
        const Rgb bg = canvas.getPixel(x, y);
        const float a = std::clamp(alpha, 0.0f, 1.0f);
        canvas.setPixel(x, y, {
            Graphics::clampByte(static_cast<float>(bg.r) + static_cast<float>(color.r) * a),
            Graphics::clampByte(static_cast<float>(bg.g) + static_cast<float>(color.g) * a),
            Graphics::clampByte(static_cast<float>(bg.b) + static_cast<float>(color.b) * a)
        });
    }

    static void splatX(Canvas& canvas, float fx, int y, Rgb color, float alpha) {
        const int x0 = static_cast<int>(std::floor(fx));
        const float frac = fx - static_cast<float>(x0);
        addGlow(canvas, x0,     y, color, alpha * (1.0f - frac));
        addGlow(canvas, x0 + 1, y, color, alpha * frac);
    }

    static void splatXY(Canvas& canvas, float fx, float fy, Rgb color, float alpha) {
        const int x0 = static_cast<int>(std::floor(fx));
        const int y0 = static_cast<int>(std::floor(fy));
        const float wx = fx - static_cast<float>(x0);
        const float wy = fy - static_cast<float>(y0);
        addGlow(canvas, x0,     y0,     color, alpha * (1.0f - wx) * (1.0f - wy));
        addGlow(canvas, x0 + 1, y0,     color, alpha * wx          * (1.0f - wy));
        addGlow(canvas, x0,     y0 + 1, color, alpha * (1.0f - wx) * wy);
        addGlow(canvas, x0 + 1, y0 + 1, color, alpha * wx          * wy);
    }

    void drawWarpChevrons(Canvas& canvas) const {
        for (int y = 0; y < Canvas::height - 1; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, {1, 3, 10});
            }
        }

        for (int wave = 0; wave < 2; ++wave) {
            const float phase = std::fmod(t_ * 0.68f + static_cast<float>(wave) * 0.5f, 1.0f);
            const float travel = phase * 4.5f;

            const float fadeIn = std::clamp(phase / 0.22f, 0.0f, 1.0f);
            const float fadeOut = std::clamp((1.0f - phase) / 0.32f, 0.0f, 1.0f);
            const float intensity = fadeIn * fadeOut;

            const float hue = 195.0f + phase * 65.0f + std::sin(t_ * 0.6f) * 20.0f;
            const Rgb wingColor = Graphics::hsvToRgb(hue, 0.85f, 1.0f);
            const Rgb tipColor = Graphics::lerpColor(wingColor, {235, 252, 255}, 0.60f);

            for (int dy = -2; dy <= 2; ++dy) {
                const int y = 3 + dy;
                const float absDy = static_cast<float>(std::abs(dy));
                const float rowFalloff = 1.0f - absDy * 0.18f;
                const Rgb col = (dy == 0) ? tipColor : wingColor;

                const float rightX = 3.5f + travel - absDy * 0.95f;
                const float leftX  = 3.5f - travel + absDy * 0.95f;

                if (rightX >= 3.5f) {
                    splatX(canvas, rightX, y, col, intensity * rowFalloff);
                }
                if (leftX <= 3.5f) {
                    splatX(canvas, leftX, y, col, intensity * rowFalloff);
                }
            }
        }

        const float corePulse = 0.65f + 0.35f * std::sin(t_ * 4.2f);
        const Rgb coreColor = Graphics::lerpColor({80, 215, 255}, {255, 255, 255}, corePulse);
        addGlow(canvas, 3, 3, coreColor, 0.90f * corePulse);
        addGlow(canvas, 4, 3, coreColor, 0.90f * corePulse);
        addGlow(canvas, 3, 2, {50, 155, 255}, 0.25f * corePulse);
        addGlow(canvas, 4, 2, {50, 155, 255}, 0.25f * corePulse);
        addGlow(canvas, 3, 4, {50, 155, 255}, 0.25f * corePulse);
        addGlow(canvas, 4, 4, {50, 155, 255}, 0.25f * corePulse);
    }

    void drawCrystalArrows(Canvas& canvas) const {
        for (int y = 0; y < Canvas::height - 1; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, {2, 4, 12});
            }
        }

        constexpr float kHalfPi = std::numbers::pi_v<float> * 0.5f;
        const float baseAngle = t_ * 1.45f;
        const float hueShift = t_ * 28.0f;

        for (int edge = 0; edge < 4; ++edge) {
            const float a = baseAngle + static_cast<float>(edge) * kHalfPi;
            const float eqX = 3.5f + std::cos(a) * 1.65f;
            const float depth = std::sin(a) * 0.5f + 0.5f;

            const Rgb ridgeColor = Graphics::lerpColor(
                Graphics::hsvToRgb(hueShift + 255.0f, 0.85f, 0.55f),
                Graphics::hsvToRgb(hueShift + 190.0f, 0.55f, 1.0f),
                depth
            );
            const float alpha = 0.28f + 0.68f * depth;

            for (int y = 1; y <= 5; ++y) {
                const float frac = 1.0f - std::fabs(static_cast<float>(y) - 3.0f) * 0.5f;
                const float rx = 3.5f + (eqX - 3.5f) * frac;
                splatX(canvas, rx, y, ridgeColor, alpha * (0.65f + 0.35f * frac));
            }
        }

        const float tipGlow = 0.72f + 0.28f * std::sin(t_ * 3.6f);
        splatX(canvas, 3.5f, 1, {210, 245, 255}, tipGlow * 0.85f);
        splatX(canvas, 3.5f, 5, {210, 245, 255}, tipGlow * 0.85f);

        if (!apps_.empty()) {
            const float nudge = 0.35f * (0.5f + 0.5f * std::sin(t_ * 3.2f));
            const float glow = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(t_ * 3.2f));
            const Rgb arrowCol = Graphics::lerpColor({45, 140, 235}, {175, 235, 255}, glow);

            splatX(canvas, 0.35f - nudge, 3, arrowCol, glow);
            splatX(canvas, 1.20f - nudge, 2, arrowCol, glow * 0.55f);
            splatX(canvas, 1.20f - nudge, 4, arrowCol, glow * 0.55f);

            splatX(canvas, 6.65f + nudge, 3, arrowCol, glow);
            splatX(canvas, 5.80f + nudge, 2, arrowCol, glow * 0.55f);
            splatX(canvas, 5.80f + nudge, 4, arrowCol, glow * 0.55f);
        }
    }

    void drawInfinityRibbon(Canvas& canvas) const {
        for (int y = 0; y < Canvas::height - 1; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, {1, 3, 10});
            }
        }

        constexpr int kTrailSteps = 16;
        for (int i = kTrailSteps - 1; i >= 0; --i) {
            const float sampleT = t_ * 2.1f - static_cast<float>(i) * 0.14f;
            const float fx = 3.5f + std::sin(sampleT) * 2.75f;
            const float fy = 3.0f + std::sin(sampleT * 2.0f) * 1.75f;

            const float tailFrac = 1.0f - (static_cast<float>(i) / static_cast<float>(kTrailSteps));
            const float fade = tailFrac * tailFrac;
            const float hue = t_ * 45.0f - static_cast<float>(i) * 12.0f;
            Rgb col = Graphics::hsvToRgb(hue, 0.88f, 1.0f);
            if (i == 0) {
                col = Graphics::lerpColor(col, {255, 255, 255}, 0.72f);
            }

            splatXY(canvas, fx, fy, col, fade * 0.92f);
        }

        if (!apps_.empty()) {
            const float p = 0.25f + 0.55f * (0.5f + 0.5f * std::sin(t_ * 3.4f));
            addGlow(canvas, 0, 3, {80, 185, 255}, p);
            addGlow(canvas, 7, 3, {80, 185, 255}, p);
        }
    }

    void drawHomeTile(Canvas& canvas) const {
        switch (homeStyle_) {
            case HomeStyle::WarpChevrons:   drawWarpChevrons(canvas);   break;
            case HomeStyle::CrystalArrows:  drawCrystalArrows(canvas);  break;
            case HomeStyle::InfinityRibbon: drawInfinityRibbon(canvas); break;
            case HomeStyle::Count:          break;
        }
    }

    void drawSlot(std::size_t slot, Canvas& canvas) const {
        if (slot == 0) {
            drawHomeTile(canvas);
        } else {
            apps_[slot - 1]->drawIcon(canvas, t_);
        }
    }

    float paginationAlpha() const {
        if (selectedApp_ == 0) return 1.0f;
        if (slideProgress_ < 1.0f) return 1.0f;
        if (dotsTimer_ <= 0.0f) return 0.0f;
        if (dotsTimer_ >= kDotsFadeDuration) return 1.0f;
        return std::clamp(dotsTimer_ / kDotsFadeDuration, 0.0f, 1.0f);
    }

    void drawPaginationDots(Canvas& canvas, float alpha) const {
        const std::size_t count = totalSlots();
        if (count <= 1 || alpha <= 0.01f) return;

        const std::size_t visible = std::min<std::size_t>(count, static_cast<std::size_t>(Canvas::width));
        std::size_t windowStart = 0;
        if (count > visible) {
            const std::size_t half = visible / 2;
            if (selectedApp_ > half) {
                windowStart = std::min(selectedApp_ - half, count - visible);
            }
        }
        const int startX = (Canvas::width - static_cast<int>(visible)) / 2;

        if (selectedApp_ != 0) {
            for (int x = 0; x < Canvas::width; ++x) {
                const Rgb bg = canvas.getPixel(x, 7);
                canvas.setPixel(x, 7, Graphics::scaleColor(bg, 1.0f - 0.65f * alpha));
            }
        }

        const float activePulse = 0.78f + 0.22f * std::sin(t_ * 5.0f);
        for (std::size_t i = 0; i < visible; ++i) {
            const std::size_t slotIdx = windowStart + i;
            const int x = startX + static_cast<int>(i);

            Rgb dotColor;
            if (slotIdx == selectedApp_) {
                dotColor = (slotIdx == 0)
                    ? Graphics::scaleColor({110, 225, 255}, activePulse)
                    : Graphics::scaleColor({235, 245, 255}, activePulse);
            } else if (slotIdx == 0) {
                dotColor = {30, 85, 125};
            } else {
                dotColor = {42, 48, 66};
            }

            const Rgb bg = canvas.getPixel(x, 7);
            canvas.setPixel(x, 7, Graphics::lerpColor(bg, dotColor, alpha));
        }
    }

    void stepSelection(int dir) {
        const std::size_t count = totalSlots();
        if (count <= 1) return;

        prevApp_ = selectedApp_;
        slideDir_ = (dir >= 0) ? 1 : -1;
        selectedApp_ = (dir >= 0)
            ? (selectedApp_ + 1) % count
            : (selectedApp_ + count - 1) % count;
        slideProgress_ = 0.0f;
        dotsTimer_ = kDotsHoldDuration + kDotsFadeDuration;
    }

    void backToHome() {
        if (selectedApp_ == 0) return;
        const std::size_t count = totalSlots();

        prevApp_ = selectedApp_;
        slideDir_ = (count / 2 - selectedApp_ >= 0) ? 1 : -1;
        selectedApp_ = 0;
        slideProgress_ = 0.0f;
        dotsTimer_ = kDotsHoldDuration + kDotsFadeDuration;
    }

    void cycleHomeStyle(int delta) {
        const int count = static_cast<int>(HomeStyle::Count);
        const int next = (static_cast<int>(homeStyle_) + delta % count + count) % count;
        homeStyle_ = static_cast<HomeStyle>(next);
    }

public:
    explicit MenuApp(std::function<void(std::size_t appIndex)> onLaunch,
                     const std::vector<std::unique_ptr<PixelApp>>& apps)
        : onLaunch_(std::move(onLaunch)), apps_(apps) {}

    void onEnter() override {
        dotsTimer_ = kDotsHoldDuration + kDotsFadeDuration;
    }

    bool onKey(Key key) override {
        if (key == Key::Space) {
            if (selectedApp_ == 0) {
                stepSelection(1);
            } else {
                onLaunch_(selectedApp_ - 1);
            }
            return true;
        }
        if (key == Key::Right) {
            stepSelection(1);
            return true;
        }
        if (key == Key::Left) {
            stepSelection(-1);
            return true;
        }
        if (selectedApp_ == 0 && key == Key::Up) {
            cycleHomeStyle(1);
            return true;
        }
        if (selectedApp_ == 0 && key == Key::Down) {
            cycleHomeStyle(-1);
            return true;
        }
        if (key == Key::Back) {
            backToHome();
        }
        return false;
    }

    void update(float dt) override {
        t_ += dt;
        if (slideProgress_ < 1.0f) {
            slideProgress_ = std::min(1.0f, slideProgress_ + dt / kSlideDuration);
        } else if (dotsTimer_ > 0.0f) {
            dotsTimer_ = std::max(0.0f, dotsTimer_ - dt);
        }
    }

    void render(Canvas& canvas) override {
        if (slideProgress_ >= 1.0f) {
            drawSlot(selectedApp_, canvas);
        } else {
            Canvas from;
            Canvas to;
            drawSlot(prevApp_, from);
            drawSlot(selectedApp_, to);

            const float shift = Graphics::easeOutCubic(slideProgress_) * static_cast<float>(Canvas::width);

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

        drawPaginationDots(canvas, paginationAlpha());
    }

    void drawIcon(Canvas& /*canvas*/, float /*t*/) const override {}
};
