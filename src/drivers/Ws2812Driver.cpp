#include "Ws2812Driver.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

Ws2812Driver::Ws2812Driver(const Ws2812Config& config) : config_(config) {
    buildGammaLut(config_.gamma);

#ifdef ENABLE_WS2812
    ledstring_.freq = WS2811_TARGET_FREQ; // 800 kHz
    ledstring_.dmanum = config_.dmaChannel;

    config_.brightness = std::min<uint8_t>(config_.brightness, MAX_BRIGHTNESS);

    ledstring_.channel[0].gpionum = config_.gpioPin;
    ledstring_.channel[0].invert = 0;
    ledstring_.channel[0].count = Canvas::pixelsCount;
    ledstring_.channel[0].strip_type = WS2812_STRIP; // GRB wire order
    ledstring_.channel[0].brightness = config_.brightness;

    ledstring_.channel[1].gpionum = 0;
    ledstring_.channel[1].count = 0;

    const ws2811_return_t ret = ws2811_init(&ledstring_);
    if (ret != WS2811_SUCCESS) {
        throw std::runtime_error(
            std::string("ws2811_init failed: ") + ws2811_get_return_t_str(ret)
        );
    }
    initialized_ = true;
#else
    throw std::runtime_error("Ws2812Driver requires building with -DENABLE_WS2812=ON");
#endif
}

Ws2812Driver::~Ws2812Driver() {
#ifdef ENABLE_WS2812
    if (initialized_) {
        for (int i = 0; i < Canvas::pixelsCount; ++i) {
            ledstring_.channel[0].leds[i] = 0;
        }
        ws2811_render(&ledstring_);
        ws2811_fini(&ledstring_);
    }
#endif
}

void Ws2812Driver::buildGammaLut(double gamma) {
    for (int i = 0; i < 256; ++i) {
        const double normalized = static_cast<double>(i) / 255.0;
        const int corrected = static_cast<int>(std::round(std::pow(normalized, gamma) * 255.0));
        gammaLut_[static_cast<size_t>(i)] = static_cast<uint8_t>(std::clamp(corrected, 0, 255));
    }
}

int Ws2812Driver::mapIndex(int x, int y) const {
    if (config_.flipX) x = Canvas::width - 1 - x;
    if (config_.flipY) y = Canvas::height - 1 - y;
    if (config_.serpentine && (y % 2 == 1)) {
        x = Canvas::width - 1 - x;
    }
    return y * Canvas::width + x;
}

void Ws2812Driver::setBrightness(uint8_t brightness) {
    brightness = std::min<uint8_t>(brightness, MAX_BRIGHTNESS);
    config_.brightness = brightness;
#ifdef ENABLE_WS2812
    if (initialized_) {
        ledstring_.channel[0].brightness = brightness;
    }
#endif
}

void Ws2812Driver::render(const Canvas& canvas) {
#ifdef ENABLE_WS2812
    if (!initialized_) return;

    // Estimate worst-case current (~20 mA per channel at 255) and scale down if needed
    float powerScale = 1.0f;
    if (config_.maxCurrentMa > 0) {
        int channelSum = 0;
        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const Rgb px = canvas.getPixel(x, y);
                channelSum += gammaLut_[px.r] + gammaLut_[px.g] + gammaLut_[px.b];
            }
        }
        const float brightnessRatio = static_cast<float>(config_.brightness) / 255.0f;
        const float estimatedMa = static_cast<float>(channelSum) * (20.0f / 255.0f) * brightnessRatio;
        if (estimatedMa > static_cast<float>(config_.maxCurrentMa)) {
            powerScale = static_cast<float>(config_.maxCurrentMa) / estimatedMa;
        }
    }

    for (int y = 0; y < Canvas::height; ++y) {
        for (int x = 0; x < Canvas::width; ++x) {
            const Rgb px = canvas.getPixel(x, y);
            const uint8_t r = static_cast<uint8_t>(gammaLut_[px.r] * powerScale);
            const uint8_t g = static_cast<uint8_t>(gammaLut_[px.g] * powerScale);
            const uint8_t b = static_cast<uint8_t>(gammaLut_[px.b] * powerScale);

            const int idx = mapIndex(x, y);
            // rpi_ws281x expects 0x00RRGGBB; strip_type handles GRB ordering on wire
            ledstring_.channel[0].leds[idx] =
                (static_cast<ws2811_led_t>(r) << 16) |
                (static_cast<ws2811_led_t>(g) << 8)  |
                static_cast<ws2811_led_t>(b);
        }
    }

    ws2811_render(&ledstring_);
#else
    (void)canvas;
#endif
}

