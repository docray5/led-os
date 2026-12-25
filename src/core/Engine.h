#pragma once

#include "Canvas.h"
#include "core/Transition.h"
#include "inputs/InputSystem.h"
#include "drivers/DisplayDriver.h"
#include <cstdint>
#include <memory>
#include "apps/PixelApp.h"
#include <atomic>
#include <vector>
#include "apps/MenuApp.h"
#include "core/BootAnimation.h"

class Engine {
    private:
        Canvas canvas_;
        std::unique_ptr<DisplayDriver> display_;
        std::unique_ptr<InputSystem> input_;

        std::atomic<bool> running_{false};
        std::vector<std::unique_ptr<PixelApp>> apps_;
        std::unique_ptr<MenuApp> menuApp_;
        PixelApp* activeApp_ = nullptr;
        Transition transition_;

        bool bootEnabled_ = true;
        BootAnimation bootAnim_;

    public:
        Engine(std::unique_ptr<DisplayDriver> display, std::unique_ptr<InputSystem> input);
        void run(int fps = 30);
        void setApp(PixelApp* app);
        void addApp(std::unique_ptr<PixelApp> app);
        void setBootAnimationEnabled(bool enabled) { bootEnabled_ = enabled; }
        void stop();
        void setBrightness(uint8_t brightness);

};
