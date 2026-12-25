#pragma once

#include "DisplayDriver.h"
#include <array>
#include <atomic>
#include <cstdint>

#ifdef ENABLE_WS2812
#include <mutex>
#include <thread>
#include <ws2811.h>
#endif

struct Ws2812Config {
    int gpioPin = 18;
    int dmaChannel = 10;
    uint8_t brightness = 80;
    bool serpentine = true;
    bool flipX = false;
    bool flipY = false;
    int maxCurrentMa = 1000;
    double gamma = 2.2;
};

class Ws2812Driver : public DisplayDriver {
    public:
        explicit Ws2812Driver(const Ws2812Config& config = {});
        ~Ws2812Driver() override;

        Ws2812Driver(const Ws2812Driver&) = delete;
        Ws2812Driver& operator=(const Ws2812Driver&) = delete;

        void render(const Canvas& canvas) override;
        void setBrightness(uint8_t brightness) override;

    private:
        struct FloatRgb {
            float r = 0.0f;
            float g = 0.0f;
            float b = 0.0f;
        };

        int mapIndex(int x, int y) const;
        void buildGammaLut(double gamma);

        Ws2812Config config_;
        std::atomic<uint8_t> brightness_{80};
        std::array<float, 256> gammaLut_{};

        constexpr static uint8_t MAX_BRIGHTNESS = 100;

#ifdef ENABLE_WS2812
        void refreshLoop();

        ws2811_t ledstring_{};
        bool initialized_ = false;

        std::mutex targetMutex_;
        std::array<FloatRgb, Canvas::pixelsCount> targetRgb_{};
        std::atomic<bool> running_{false};
        std::thread refreshThread_;
#endif
};

