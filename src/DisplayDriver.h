#pragma once

#include "Canvas.h"

class DisplayDriver {
    public:
        virtual void render(Canvas canvas);
};

