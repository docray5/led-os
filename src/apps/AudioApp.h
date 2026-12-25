#pragma once

#include "apps/PixelApp.h"
#include "audio/AudioAnalyzer.h"
#include "audio/AudioCapture.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

class AudioApp : public PixelApp {
private:
    enum class VisualMode {
        SpectrumBars = 0,
        MirrorWave,
        RadialPulse,
        Count
    };

    AudioCapture capture_;
    VisualMode mode_ = VisualMode::SpectrumBars;

    std::array<float, AudioAnalyzer::kBands> smooth_{};
    std::array<float, AudioAnalyzer::kBands> peaks_{};
    float gain_ = 1.15f;
    float t_ = 0.0f;
    float sourceBannerTimer_ = 0.0f;

    void renderSpectrumBars(Canvas& canvas) const {
        for (int x = 0; x < Canvas::width; ++x) {
            const float level = smooth_[static_cast<std::size_t>(x)] * static_cast<float>(Canvas::height);
            const float peakY = (static_cast<float>(Canvas::height) - 1.0f) -
                                peaks_[static_cast<std::size_t>(x)] * static_cast<float>(Canvas::height - 1);

            for (int y = 0; y < Canvas::height; ++y) {
                const float rowFromBottom = static_cast<float>(Canvas::height - 1 - y);
                const float fill = std::clamp(level - rowFromBottom, 0.0f, 1.0f);
                if (fill <= 0.01f) continue;

                // Green (bottom) -> Yellow (mid) -> Red/Magenta (top)
                const float heightFrac = rowFromBottom / static_cast<float>(Canvas::height - 1);
                const Rgb barColor = (heightFrac < 0.55f)
                    ? Graphics::lerpColor({20, 220, 75}, {255, 200, 20}, heightFrac / 0.55f)
                    : Graphics::lerpColor({255, 200, 20}, {255, 25, 65}, (heightFrac - 0.55f) / 0.45f);

                canvas.setPixel(x, y, Graphics::scaleColor(barColor, fill));
            }

            // Crisp falling peak-hold dot
            if (peaks_[static_cast<std::size_t>(x)] > 0.06f) {
                const int py = std::clamp(static_cast<int>(std::round(peakY)), 0, Canvas::height - 1);
                canvas.setPixel(x, py, {235, 248, 255});
            }
        }
    }

    void renderMirrorWave(Canvas& canvas) const {
        for (int x = 0; x < Canvas::width; ++x) {
            const float halfH = smooth_[static_cast<std::size_t>(x)] * 4.0f;
            const float hue = t_ * 35.0f + static_cast<float>(x) * 28.0f;
            const Rgb colColor = Graphics::hsvToRgb(hue, 0.92f, 1.0f);

            for (int y = 0; y < Canvas::height; ++y) {
                const float dist = std::fabs(static_cast<float>(y) - 3.5f);
                const float fill = std::clamp(halfH - dist + 0.5f, 0.0f, 1.0f);
                if (fill > 0.01f) {
                    const Rgb c = Graphics::lerpColor(colColor, {255, 255, 255}, (1.0f - dist / 4.0f) * 0.35f);
                    canvas.setPixel(x, y, Graphics::scaleColor(c, fill));
                }
            }
        }
    }

    void renderRadialPulse(Canvas& canvas) const {
        const float bass = 0.55f * smooth_[0] + 0.45f * smooth_[1];
        const float mid  = 0.34f * (smooth_[2] + smooth_[3] + smooth_[4]);
        const float high = 0.34f * (smooth_[5] + smooth_[6] + smooth_[7]);

        const float maxR = 1.0f + bass * 4.2f;
        const float baseHue = t_ * 30.0f + mid * 120.0f;

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const float d = std::hypot(static_cast<float>(x) - 3.5f,
                                           static_cast<float>(y) - 3.5f);

                const float ring = std::exp(-std::pow((d - maxR) / 1.05f, 2.0f));
                const float core = std::exp(-d * d * 0.45f) * (0.25f + 0.75f * bass);
                const float energy = std::clamp(ring * (0.45f + 0.55f * mid) + core, 0.0f, 1.0f);
                if (energy < 0.03f) continue;

                Rgb c = Graphics::hsvToRgb(baseHue + d * 26.0f, 0.90f, 1.0f);
                if (high > 0.45f && d > 2.4f) {
                    c = Graphics::lerpColor(c, {235, 250, 255}, (high - 0.45f) * 1.1f);
                }
                canvas.setPixel(x, y, Graphics::scaleColor(c, energy));
            }
        }
    }

    void toggleSource() {
        const auto next = (capture_.source() == AudioCapture::Source::UsbMic)
            ? AudioCapture::Source::NetworkUdp
            : AudioCapture::Source::UsbMic;
        capture_.setSource(next);
        sourceBannerTimer_ = 1.6f;
    }

public:
    explicit AudioApp(std::string alsaDevice = "plughw:1,0",
                      uint16_t udpPort = 5555,
                      AudioCapture::Source defaultSource = AudioCapture::Source::UsbMic)
        : capture_(std::move(alsaDevice), udpPort) {
        capture_.setSource(defaultSource);
    }

    void onEnter() override {
        smooth_.fill(0.0f);
        peaks_.fill(0.0f);
        sourceBannerTimer_ = 1.2f;
        capture_.start();
    }

    void onExit() override {
        capture_.stop();
    }

    bool onKey(Key key) override {
        if (key == Key::Space) {
            const int count = static_cast<int>(VisualMode::Count);
            mode_ = static_cast<VisualMode>((static_cast<int>(mode_) + 1) % count);
            return true;
        }
        if (key == Key::Left || key == Key::Right) {
            toggleSource();
            return true;
        }
        if (key == Key::Up) {
            gain_ = std::min(3.0f, gain_ + 0.2f);
            return true;
        }
        if (key == Key::Down) {
            gain_ = std::max(0.4f, gain_ - 0.2f);
            return true;
        }
        return false;
    }

    void update(float dt) override {
        t_ += dt;
        if (sourceBannerTimer_ > 0.0f) {
            sourceBannerTimer_ = std::max(0.0f, sourceBannerTimer_ - dt);
        }

        const auto raw = capture_.getBands();
        const float attack  = std::min(1.0f, dt * 28.0f);
        const float release = std::min(1.0f, dt * 7.5f);

        for (std::size_t i = 0; i < AudioAnalyzer::kBands; ++i) {
            const float target = std::clamp(raw[i] * gain_, 0.0f, 1.0f);
            const float rate = (target > smooth_[i]) ? attack : release;
            smooth_[i] += (target - smooth_[i]) * rate;

            if (smooth_[i] >= peaks_[i]) {
                peaks_[i] = smooth_[i];
            } else {
                peaks_[i] = std::max(0.0f, peaks_[i] - dt * 0.85f);
            }
        }
    }

    void render(Canvas& canvas) override {
        switch (mode_) {
            case VisualMode::SpectrumBars: renderSpectrumBars(canvas); break;
            case VisualMode::MirrorWave:   renderMirrorWave(canvas);   break;
            case VisualMode::RadialPulse:  renderRadialPulse(canvas);  break;
            case VisualMode::Count:        break;
        }

        // Subtle standby pulse when waiting for mic/network packets
        if (!capture_.hasSignal()) {
            const float idle = 0.25f + 0.75f * (0.5f + 0.5f * std::sin(t_ * 3.0f));
            const Rgb dot = (capture_.source() == AudioCapture::Source::UsbMic)
                ? Rgb{40, 220, 90}
                : Rgb{45, 190, 255};
            canvas.setPixel(3, 7, Graphics::scaleColor(dot, idle * 0.55f));
            canvas.setPixel(4, 7, Graphics::scaleColor(dot, idle * 0.55f));
        }

        // Brief top-corner source indicator on mode switch: Green left = Mic, Cyan right = UDP
        if (sourceBannerTimer_ > 0.0f) {
            const float a = std::min(1.0f, sourceBannerTimer_ / 0.4f);
            if (capture_.source() == AudioCapture::Source::UsbMic) {
                canvas.setPixel(0, 0, Graphics::scaleColor({45, 255, 95}, a));
                canvas.setPixel(1, 0, Graphics::scaleColor({45, 255, 95}, a));
            } else {
                canvas.setPixel(6, 0, Graphics::scaleColor({45, 210, 255}, a));
                canvas.setPixel(7, 0, Graphics::scaleColor({45, 210, 255}, a));
            }
        }
    }

    void drawIcon(Canvas& canvas, float t) const override {
        // Animated rainbow equalizer bars
        for (int x = 1; x <= 6; ++x) {
            const float wave = 0.5f + 0.5f * std::sin(t * 4.5f + static_cast<float>(x) * 1.15f);
            const float h = 1.5f + wave * 4.5f;
            for (int y = 1; y <= 6; ++y) {
                const float fromBottom = static_cast<float>(6 - y);
                if (fromBottom < h) {
                    const float frac = fromBottom / 5.0f;
                    const Rgb c = Graphics::hsvToRgb(120.0f - frac * 115.0f, 0.92f, 1.0f);
                    canvas.setPixel(x, y, c);
                }
            }
        }
    }
};

