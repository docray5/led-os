#pragma once

#include "Canvas.h"
#include "Types.h"

class PixelApp {
    public:
        virtual ~PixelApp() = default;

        virtual void render(Canvas& canvas) = 0;
        virtual void onExit() {}
        virtual void onEnter() {}
        virtual void onKey(Key key) {}
        virtual void update(float dt) = 0;
};
