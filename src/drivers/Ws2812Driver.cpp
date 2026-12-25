#include "Ws2812Driver.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

#ifdef ENABLE_WS2812
#include <chrono>
#endif

Ws2812Driver::Ws2812Driver(const Ws2812Config& config) : config_(config) {
    config_.brightness = std::min<uint8_t>(config_.brightness, MAX_BRIGHTNESS);
    brightness_.store(config_.brightness);
    buildGammaLut(config_.gamma);

#ifdef ENABLE_WS2812
    ledstring_.freq = WS2811_TARGET_FREQ; // 800 kHz
    ledstring_.dmanum = config_.dmaChannel;

    ledstring_.channel[0].gpionum = config_.gpioPin;
    ledstring_.channel[0].invert = 0;
    ledstring_.channel[0].count = Canvas::pixelsCount;
    ledstring_.channel[0].strip_type = WS2812_STRIP; // GRB wire order
    // Keep hardware scale at 255; brightness + MAX_BRIGHTNESS are applied in float before dithering
    ledstring_.channel[0].brightness = 255;

    ledstring_.channel[1].gpionum = 0;
    ledstring_.channel[1].count = 0;

    const ws2811_return_t ret = ws2811_init(&ledstring_);
    if (ret != WS2811_SUCCESS) {
        throw std::runtime_error(
            std::string("ws2811_init failed: ") + ws2811_get_return_t_str(ret)
        );
    }
    initialized_ = true;
    running_.store(true);
    refreshThread_ = std::thread(&Ws2812Driver::refreshLoop, this);
#else
    throw std::runtime_error("Ws2812Driver requires building with -DENABLE_WS2812=ON");
#endif
}

Ws2812Driver::~Ws2812Driver() {
#ifdef ENABLE_WS2812
    if (running_.exchange(false)) {
        if (refreshThread_.joinable()) {
            refreshThread_.join();
        }
    }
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
        gammaLut_[static_cast<std::size_t>(i)] =
            static_cast<float>(std::pow(normalized, gamma) * 255.0);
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
    const uint8_t clamped = std::min<uint8_t>(brightness, MAX_BRIGHTNESS);
    config_.brightness = clamped;
    brightness_.store(clamped);
}

void Ws2812Driver::render(const Canvas& canvas) {
#ifdef ENABLE_WS2812
    if (!initialized_) return;

    const float brightnessRatio = static_cast<float>(brightness_.load()) / 255.0f;

    // Estimate worst-case current (~20 mA per channel at 255) and scale down if needed
    float powerScale = 1.0f;
    if (config_.maxCurrentMa > 0) {
        float channelSum = 0.0f;
        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const Rgb px = canvas.getPixel(x, y);
                channelSum += gammaLut_[px.r] + gammaLut_[px.g] + gammaLut_[px.b];
            }
        }
        const float estimatedMa = channelSum * (20.0f / 255.0f) * brightnessRatio;
        if (estimatedMa > static_cast<float>(config_.maxCurrentMa)) {
            powerScale = static_cast<float>(config_.maxCurrentMa) / estimatedMa;
        }
    }

    const float totalScale = brightnessRatio * powerScale;
    std::array<FloatRgb, Canvas::pixelsCount> nextTarget{};

    for (int y = 0; y < Canvas::height; ++y) {
        for (int x = 0; x < Canvas::width; ++x) {
            const Rgb px = canvas.getPixel(x, y);
            const std::size_t idx = static_cast<std::size_t>(y * Canvas::width + x);
            nextTarget[idx] = {
                gammaLut_[px.r] * totalScale,
                gammaLut_[px.g] * totalScale,
                gammaLut_[px.b] * totalScale
            };
        }
    }

    std::lock_guard<std::mutex> lock(targetMutex_);
    targetRgb_ = nextTarget;
#else
    (void)canvas;
#endif
}

#ifdef ENABLE_WS2812
void Ws2812Driver::refreshLoop() {
    using clock = std::chrono::steady_clock;
    constexpr auto kRefreshPeriod = std::chrono::microseconds(4167); // ~240 Hz

    static constexpr float kInitPhase[2][2] = {
        {0.00f, 0.50f},
        {0.75f, 0.25f}
    };

    std::array<FloatRgb, Canvas::pixelsCount> err{};
    for (int y = 0; y < Canvas::height; ++y) {
        for (int x = 0; x < Canvas::width; ++x) {
            const float p = kInitPhase[y & 1][x & 1];
            err[static_cast<std::size_t>(y * Canvas::width + x)] = {p, p, p};
        }
    }

    auto quantize = [](float target, float& accum, float phase) -> uint8_t {
        // Below 0.25 at 240 Hz would pulse slower than 60 Hz; clamp cleanly to black
        if (target < 0.25f) {
            accum = phase;
            return 0;
        }
        accum += target;
        const int stepped = static_cast<int>(std::floor(accum));
        accum -= static_cast<float>(stepped);
        return static_cast<uint8_t>(std::clamp(stepped, 0, static_cast<int>(MAX_BRIGHTNESS)));
    };

    std::array<FloatRgb, Canvas::pixelsCount> localTarget{};
    auto nextTick = clock::now();

    while (running_.load()) {
        {
            std::lock_guard<std::mutex> lock(targetMutex_);
            localTarget = targetRgb_;
        }

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const std::size_t i = static_cast<std::size_t>(y * Canvas::width + x);
                const float phase = kInitPhase[y & 1][x & 1];

                const uint8_t r = quantize(localTarget[i].r, err[i].r, phase);
                const uint8_t g = quantize(localTarget[i].g, err[i].g, phase);
                const uint8_t b = quantize(localTarget[i].b, err[i].b, phase);

                const int ledIdx = mapIndex(x, y);
                ledstring_.channel[0].leds[ledIdx] =
                    (static_cast<ws2811_led_t>(r) << 16) |
                    (static_cast<ws2811_led_t>(g) << 8)  |
                    static_cast<ws2811_led_t>(b);
            }
        }

        ws2811_render(&ledstring_);

        nextTick += kRefreshPeriod;
        const auto now = clock::now();
        if (now < nextTick) {
            std::this_thread::sleep_until(nextTick);
        } else {
            nextTick = now;
        }
    }
}
#endif

