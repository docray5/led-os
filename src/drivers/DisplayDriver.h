#pragma once

#include "core/Canvas.h"
#include <cstdint>

class DisplayDriver {
    public:
        virtual ~DisplayDriver() = default;
        virtual void render(const Canvas& canvas) = 0;
        virtual void setBrightness(uint8_t /*brightness*/){}
};

