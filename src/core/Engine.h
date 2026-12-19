#pragma once

#include "Canvas.h"
#include "inputs/InputSystem.h"
#include "drivers/DisplayDriver.h"
#include <memory>
#include "apps/PixelApp.h"
#include <atomic>

class Engine {
    private:
        Canvas canvas_;
        std::unique_ptr<DisplayDriver> display_;
        std::unique_ptr<InputSystem> input_;
        std::unique_ptr<PixelApp> currentApp_;
        std::atomic<bool> running_{false};

    public:
        Engine(std::unique_ptr<DisplayDriver> display,
           std::unique_ptr<InputSystem> input);
        void run(int fps = 30);
        void setApp(std::unique_ptr<PixelApp> app);
        void stop();

};
