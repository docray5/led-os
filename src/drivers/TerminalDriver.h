#pragma once

#include "DisplayDriver.h"

class TerminalDriver : public DisplayDriver {
    public:
        ~TerminalDriver() override;
        void render(const Canvas& canvas) override;
        void setBrightness(uint8_t brightness) override;

    private:
        uint8_t brightness_ = 255;
        bool initialized_ = false;
};
