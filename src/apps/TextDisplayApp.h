#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

class TextDisplayApp : public PixelApp {
private:
    enum class Theme {
        Rainbow = 0,
        CyberCyan,
        FireGlow,
        MatrixGreen,
        Festive,
        WarmWhite,
        Count
    };

    std::vector<std::string> messages_{
        "LED OS",
        "HELLO WORLD!",
        "RASPBERRY PI",
        "MERRY CHRISTMAS!",
        "HAPPY NEW YEAR!"
    };

    std::size_t currentMsg_ = 0;
    Theme theme_ = Theme::Rainbow;
    float t_ = 0.0f;
    float scrollPos_ = 0.0f;
    float scrollSpeed_ = 9.0f; // pixels per second

    Rgb shadePixel(int x, int y) const {
        const float fx = static_cast<float>(x);
        const float fy = static_cast<float>(y);

        switch (theme_) {
            case Theme::Rainbow:
                return Graphics::hsvToRgb(t_ * 75.0f + fx * 28.0f + fy * 14.0f, 0.95f, 1.0f);

            case Theme::CyberCyan: {
                const float w = 0.5f + 0.5f * std::sin(t_ * 3.2f - fx * 0.6f);
                return Graphics::lerpColor({25, 165, 255}, {195, 245, 255}, w);
            }

            case Theme::FireGlow: {
                const float v = std::clamp(static_cast<float>(y - 1) / 4.0f, 0.0f, 1.0f);
                const float flicker = 0.85f + 0.15f * std::sin(t_ * 7.0f + fx * 0.9f);
                return Graphics::scaleColor(Graphics::lerpColor({255, 230, 50}, {255, 40, 15}, v), flicker);
            }

            case Theme::MatrixGreen: {
                const float w = 0.5f + 0.5f * std::sin(t_ * 4.0f + fx * 0.7f - fy * 0.5f);
                return Graphics::lerpColor({20, 190, 45}, {175, 255, 185}, w);
            }

            case Theme::Festive: {
                const float phase = std::fmod(t_ * 1.4f + (fx + fy) * 0.22f, 3.0f);
                if (phase < 1.0f) return Graphics::lerpColor({255, 25, 30}, {245, 235, 220}, phase);
                if (phase < 2.0f) return Graphics::lerpColor({245, 235, 220}, {20, 215, 60}, phase - 1.0f);
                return Graphics::lerpColor({20, 215, 60}, {255, 25, 30}, phase - 2.0f);
            }

            case Theme::WarmWhite:
                return {255, 242, 218};

            case Theme::Count:
                break;
        }
        return {255, 255, 255};
    }

    void cycleMessage(int delta) {
        if (messages_.empty()) return;
        const int count = static_cast<int>(messages_.size());
        const int next = (static_cast<int>(currentMsg_) + delta % count + count) % count;
        currentMsg_ = static_cast<std::size_t>(next);
        scrollPos_ = 0.0f;
    }

    void cycleTheme() {
        const int count = static_cast<int>(Theme::Count);
        theme_ = static_cast<Theme>((static_cast<int>(theme_) + 1) % count);
    }

public:
    void setMessage(std::string text) {
        if (text.empty()) return;
        messages_[currentMsg_] = std::move(text);
        scrollPos_ = 0.0f;
    }

    void addMessage(std::string text) {
        if (text.empty()) return;
        messages_.push_back(std::move(text));
        currentMsg_ = messages_.size() - 1;
        scrollPos_ = 0.0f;
    }

    void onEnter() override {
        scrollPos_ = 0.0f;
    }

    bool onKey(Key key) override {
        if (key == Key::Right) {
            cycleMessage(1);
            return true;
        }
        if (key == Key::Left) {
            cycleMessage(-1);
            return true;
        }
        if (key == Key::Space) {
            cycleTheme();
            return true;
        }
        if (key == Key::Up) {
            scrollSpeed_ = std::min(18.0f, scrollSpeed_ + 1.5f);
            return true;
        }
        if (key == Key::Down) {
            scrollSpeed_ = std::max(4.0f, scrollSpeed_ - 1.5f);
            return true;
        }
        return false;
    }

    void update(float dt) override {
        t_ += dt;
        scrollPos_ += dt * scrollSpeed_;
    }

    void render(Canvas& canvas) override {
        if (messages_.empty()) return;

        const std::string& msg = messages_[currentMsg_];
        const float originX = static_cast<float>(Canvas::width) - scrollPos_;

        Graphics::drawScrollingText(canvas, msg, originX, 1, [this](int x, int y) {
            return shadePixel(x, y);
        });

        const int dotX = static_cast<int>(currentMsg_) % Canvas::width;
        canvas.setPixel(dotX, 7, Graphics::scaleColor(shadePixel(dotX, 3), 0.35f));
    }

    void drawIcon(Canvas& canvas, float t) const override {
        const float originX = static_cast<float>(Canvas::width) - t * 6.5f;
        Graphics::drawScrollingText(
            canvas,
            "ABC",
            originX,
            1,
            [t](int x, int y) {
                return Graphics::hsvToRgb(t * 90.0f + static_cast<float>(x) * 32.0f + static_cast<float>(y) * 12.0f,
                                          0.92f,
                                          1.0f);
            },
            1,
            true,
            4
        );

        for (int x = 1; x <= 6; ++x) {
            canvas.setPixel(x, 7, {30, 35, 50});
        }
    }
};

