#pragma once

#include "DisplayDriver.h"
#include <array>
#include <cstdint>

#ifdef ENABLE_WS2812
#include <ws2811.h>
#endif

struct Ws2812Config {
    int gpioPin = 18; // GPIO 18 (PWM) or GPIO 10 (SPI, avoids audio conflict)
    int dmaChannel = 10; // Safe DMA channel on Raspberry Pi 3B
    uint8_t brightness = 80; // Conservative default (0-255)
    bool serpentine = true; // True for zig-zag rows, false for progressive rows
    bool flipX = false;
    bool flipY = false;
    int maxCurrentMa = 1000; // Software power cap (0 = disabled)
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
        int mapIndex(int x, int y) const;
        void buildGammaLut(double gamma);

        Ws2812Config config_;
        std::array<uint8_t, 256> gammaLut_{};

        constexpr static uint8_t MAX_BRIGHTNESS = 100;

#ifdef ENABLE_WS2812
        ws2811_t ledstring_{};
        bool initialized_ = false;
#endif
};

