#include "apps/AmbientApp.h"
#include "apps/AudioApp.h"
#include "apps/BrightnessApp.h"
#include "apps/CarDodgeApp.h"
#include "apps/ClockApp.h"
#include "apps/SnakeApp.h"
#include "apps/TextDisplayApp.h"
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

    void printHelp(const char* prog) {
        std::cout
            << "Usage: " << prog << " [options]\n"
            << "  --ws2812               Use Raspberry Pi WS2812B LED matrix driver\n"
            << "  --no-serpentine        Use progressive row wiring layout\n"
            << "  --flip-x               Mirror horizontally\n"
            << "  --flip-y               Mirror vertically\n"
            << "  --pin <gpio>           GPIO pin (default: 18)\n"
            << "  --brightness <0-255>   LED brightness (capped at 100 on WS2812)\n"
            << "  --help                 Show this message\n";
    }
}

int main(int argc, char* argv[]) {
    bool useWs = false;
    
    bool audioStartUdp = false;
    std::string audioDev = "plughw:1,0";
    uint16_t audioPort = 5555;
    Ws2812Config wsConfig{};

    const uint8_t maxBright  = useWs ? 100 : 255;
    const uint8_t initBright = useWs
        ? std::min<uint8_t>(wsConfig.brightness, maxBright)
        : 255;
    const uint8_t minBright  = useWs ? 5 : 12;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--ws2812") useWs = true;
        else if (arg == "--no-serpentine") wsConfig.serpentine = false;
        else if (arg == "--flip-x") wsConfig.flipX = true;
        else if (arg == "--flip-y") wsConfig.flipY = true;
        else if (arg == "--pin" && i + 1 < argc) wsConfig.gpioPin = std::stoi(argv[++i]);
        else if (arg == "--brightness" && i + 1 < argc) wsConfig.brightness = static_cast<uint8_t>(std::clamp(std::stoi(argv[++i]), 0, 255));
        else if (arg == "--audio-dev" && i + 1 < argc) {
            audioDev = argv[++i];
        } else if (arg == "--audio-port" && i + 1 < argc) {
            audioPort = static_cast<uint16_t>(std::clamp(std::stoi(argv[++i]), 1, 65535));
        }
        else if (arg == "--help" || arg == "-h") {
            printHelp(argv[0]);
            return 0;
        }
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

        const auto audioSource = audioStartUdp
            ? AudioCapture::Source::NetworkUdp
            : AudioCapture::Source::UsbMic;

        engine.addApp(std::make_unique<DemoApp>());
        engine.addApp(std::make_unique<SnakeApp>());
        engine.addApp(std::make_unique<CarDodgeApp>());
        engine.addApp(std::make_unique<AmbientApp>());
        engine.addApp(std::make_unique<ClockApp>());
        engine.addApp(std::make_unique<TextDisplayApp>());
        engine.addApp(std::make_unique<AudioApp>(audioDev, audioPort, audioSource));
        engine.addApp(std::make_unique<BrightnessApp>( [&engine](uint8_t b) { engine.setBrightness(b); }, initBright, maxBright, minBright));

        engine.run(useWs ? 60 : 30);
    } catch (std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
