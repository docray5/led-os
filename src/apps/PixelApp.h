#pragma once

#include "core/Canvas.h"
#include "core/Types.h"

class PixelApp {
    public:
        virtual ~PixelApp() = default;

        virtual void render(Canvas& canvas) = 0;
        virtual void onExit() {}
        virtual void onEnter() {}
        virtual bool onKey(Key /*key*/) { return false; }
        virtual void update(float dt) = 0;

        virtual void drawIcon(Canvas& canvas, float t) const = 0;
};
