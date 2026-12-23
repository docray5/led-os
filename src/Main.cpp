#include "apps/AmbientApp.h"
#include "apps/CarDodgeApp.h"
#include "apps/SnakeApp.h"
#include "drivers/TerminalDriver.h"
#include "inputs/TerminalInput.h"
#include "core/Engine.h"
#include "apps/DemoApp.h"
#include "drivers/Ws2812Driver.h"
#include <exception>
#include <iostream>
#include <memory>
#include <csignal>
#include <string>

namespace {
    Engine* enginePtr = nullptr;

    void onSignal(int) {
        if (enginePtr) enginePtr->stop();
    }
}

int main(int argc, char* argv[]) {
    bool useWs = false;
    Ws2812Config wsConfig{};

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--ws2812") useWs = true;
        else if (arg == "--no-serpentine") wsConfig.serpentine = false;
        else if (arg == "--flip-x") wsConfig.flipX = true;
        else if (arg == "--flip-y") wsConfig.flipY = true;
        else if (arg == "--pin" && i + 1 < argc) wsConfig.gpioPin = std::stoi(argv[++i]);
        else if (arg == "--brightness" && i + 1 < argc) wsConfig.brightness = static_cast<uint8_t>(std::stoi(argv[++i]));
    }

    try {
        std::unique_ptr<DisplayDriver> display;
        if (useWs) {
            display = std::make_unique<Ws2812Driver>(wsConfig);
        } else {
            display = std::make_unique<TerminalDriver>();
        }

        Engine engine(std::move(display), std::make_unique<TerminalInput>());

        enginePtr = &engine;
        std::signal(SIGINT, onSignal);
        std::signal(SIGTERM, onSignal);

        engine.addApp(std::make_unique<DemoApp>());
        engine.addApp(std::make_unique<SnakeApp>());
        engine.addApp(std::make_unique<CarDodgeApp>());
        engine.addApp(std::make_unique<AmbientApp>());
        engine.run(30);
    } catch (std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
