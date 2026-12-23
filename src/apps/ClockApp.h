#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <numbers>
#include <string>

class ClockApp : public PixelApp {
private:
    enum class Mode {
        Flip = 0,
        Scroll,
        Binary,
        Count
    };

    Mode mode_ = Mode::Flip;
    bool use12Hour_ = false;
    float t_ = 0.0f;
    float scrollPos_ = 0.0f;

    static std::tm currentLocalTime() {
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_r(&now, &local);
        return local;
    }

    static std::string twoDigits(int value) {
        std::string s(2, '0');
        s[0] = static_cast<char>('0' + (value / 10) % 10);
        s[1] = static_cast<char>('0' + value % 10);
        return s;
    }

    int displayHour(const std::tm& tm) const {
        if (!use12Hour_) return tm.tm_hour;
        const int h = tm.tm_hour % 12;
        return (h == 0) ? 12 : h;
    }

    void drawSecondsBar(Canvas& canvas, int sec) const {
        const float progress = (static_cast<float>(sec) / 60.0f) * static_cast<float>(Canvas::width);
        const int fullCols = static_cast<int>(std::floor(progress));
        const float partial = progress - static_cast<float>(fullCols);

        for (int x = 0; x < Canvas::width; ++x) {
            if (x < fullCols) {
                canvas.setPixel(x, 7, {25, 85, 130});
            } else if (x == fullCols) {
                const float pulse = 0.55f + 0.45f * std::sin(t_ * 2.0f * std::numbers::pi_v<float>);
                canvas.setPixel(x, 7, Graphics::scaleColor({90, 210, 255}, std::max(0.2f, partial) * pulse));
            }
        }
    }

    void drawPmIndicator(Canvas& canvas, const std::tm& tm) const {
        if (use12Hour_ && tm.tm_hour >= 12) {
            canvas.setPixel(7, 0, {180, 60, 220});
        }
    }

    void renderFlip(Canvas& canvas, const std::tm& tm) const {
        constexpr float kHalfCycle = 2.4f;
        constexpr float kFadeWindow = 0.25f;

        const float cyclePos = std::fmod(t_, kHalfCycle * 2.0f);
        const bool showingHours = (cyclePos < kHalfCycle);
        const float localT = showingHours ? cyclePos : (cyclePos - kHalfCycle);

        float alpha = 1.0f;
        if (localT < kFadeWindow) {
            alpha = localT / kFadeWindow;
        } else if (localT > kHalfCycle - kFadeWindow) {
            alpha = (kHalfCycle - localT) / kFadeWindow;
        }
        alpha = std::clamp(alpha, 0.0f, 1.0f);

        const std::string digits = showingHours
            ? twoDigits(displayHour(tm))
            : twoDigits(tm.tm_min);

        const Rgb low  = showingHours ? Rgb{30, 170, 255} : Rgb{255, 145, 25};
        const Rgb high = showingHours ? Rgb{180, 240, 255} : Rgb{255, 235, 110};

        Graphics::drawTextCentered(canvas, digits, 1, [this, low, high, alpha](int x, int /*y*/) {
            const float wave = 0.5f + 0.5f * std::sin(t_ * 2.8f - static_cast<float>(x) * 0.55f);
            return Graphics::scaleColor(Graphics::lerpColor(low, high, wave), alpha);
        });

        // Row 0 cue: left bar = HH, right bar = MM
        const Rgb cueColor = Graphics::scaleColor(low, 0.45f * alpha);
        if (showingHours) {
            canvas.setPixel(1, 0, cueColor);
            canvas.setPixel(2, 0, cueColor);
        } else {
            canvas.setPixel(4, 0, cueColor);
            canvas.setPixel(5, 0, cueColor);
        }

        drawPmIndicator(canvas, tm);
        drawSecondsBar(canvas, tm.tm_sec);
    }

    void renderScroll(Canvas& canvas, const std::tm& tm) const {
        const std::string text = twoDigits(displayHour(tm)) + ":" + twoDigits(tm.tm_min);
        const float originX = static_cast<float>(Canvas::width) - scrollPos_;

        Graphics::drawScrollingText(canvas, text, originX, 1, [this](int x, int y) {
            const float wave = 0.5f + 0.5f * std::sin(t_ * 2.2f + static_cast<float>(x) * 0.45f - static_cast<float>(y) * 0.3f);
            return Graphics::lerpColor({40, 195, 255}, {255, 210, 75}, wave);
        });

        drawPmIndicator(canvas, tm);
        drawSecondsBar(canvas, tm.tm_sec);
    }

    void renderBinary(Canvas& canvas, const std::tm& tm) const {
        const int h = displayHour(tm);
        const int m = tm.tm_min;
        const int s = tm.tm_sec;

        struct BcdColumn {
            int x;
            int value;
            int maxBits;
            Rgb color;
        };

        const BcdColumn cols[6] = {
            {1, h / 10, 2, {40, 200, 255}},
            {2, h % 10, 4, {40, 200, 255}},
            {3, m / 10, 3, {45, 240, 105}},
            {4, m % 10, 4, {45, 240, 105}},
            {5, s / 10, 3, {255, 160, 30}},
            {6, s % 10, 4, {255, 160, 30}}
        };

        constexpr Rgb kOffDot{12, 16, 26};

        for (const BcdColumn& col : cols) {
            for (int bit = 0; bit < col.maxBits; ++bit) {
                const int y = 5 - bit; // LSB on row 5, MSB up to row 2
                const bool on = ((col.value >> bit) & 1) != 0;
                canvas.setPixel(col.x, y, on ? col.color : kOffDot);
            }
        }

        drawPmIndicator(canvas, tm);
    }

    void cycleMode(int delta) {
        const int count = static_cast<int>(Mode::Count);
        const int next = (static_cast<int>(mode_) + delta % count + count) % count;
        mode_ = static_cast<Mode>(next);
        scrollPos_ = 0.0f;
    }

public:
    void onEnter() override {
        scrollPos_ = 0.0f;
    }

    bool onKey(Key key) override {
        if (key == Key::Space || key == Key::Right) {
            cycleMode(1);
            return true;
        }
        if (key == Key::Left) {
            cycleMode(-1);
            return true;
        }
        if (key == Key::Up || key == Key::Down) {
            use12Hour_ = !use12Hour_;
            return true;
        }
        return false;
    }

    void update(float dt) override {
        t_ += dt;
        if (mode_ == Mode::Scroll) {
            scrollPos_ += dt * 7.5f;
        }
    }

    void render(Canvas& canvas) override {
        const std::tm tm = currentLocalTime();
        switch (mode_) {
            case Mode::Flip:   renderFlip(canvas, tm);   break;
            case Mode::Scroll: renderScroll(canvas, tm); break;
            case Mode::Binary: renderBinary(canvas, tm); break;
            case Mode::Count:  break;
        }
    }

    void drawIcon(Canvas& canvas, float t) const override {
        static constexpr const char* kRingMask[8] = {
            "..####..",
            ".#....#.",
            "#......#",
            "#......#",
            "#......#",
            "#......#",
            ".#....#.",
            "..####.."
        };

        Graphics::drawMask(canvas, kRingMask, 0, 0, [](int x, int y) {
            const bool isCardinal =
                ((y == 0 || y == 7) && (x == 3 || x == 4)) ||
                ((x == 0 || x == 7) && (y == 3 || y == 4));
            return isCardinal ? Rgb{120, 215, 255} : Rgb{25, 70, 125};
        });

        const float minAngle  = t * 2.2f - std::numbers::pi_v<float> * 0.5f;
        const float hourAngle = t * 0.35f - std::numbers::pi_v<float> * 0.5f;

        for (float r = 0.6f; r <= 2.3f; r += 0.55f) {
            const int mx = static_cast<int>(std::round(3.5f + std::cos(minAngle) * r));
            const int my = static_cast<int>(std::round(3.5f + std::sin(minAngle) * r));
            canvas.setPixel(mx, my, {255, 220, 80});
        }

        const int hx = static_cast<int>(std::round(3.5f + std::cos(hourAngle) * 1.3f));
        const int hy = static_cast<int>(std::round(3.5f + std::sin(hourAngle) * 1.3f));
        canvas.setPixel(hx, hy, {255, 110, 45});

        canvas.setPixel(3, 3, {255, 255, 255});
        canvas.setPixel(4, 4, {220, 235, 255});
    }
};

