#include "TerminalDriver.h"
#include "TerminalInput.h"
#include "Engine.h"
#include "DemoApp.h"
#include <exception>
#include <iostream>
#include <memory>
#include <csignal>

static Engine* enginePtr = nullptr;

void onSignal(int) {
    if (enginePtr) enginePtr->stop();
}

int main() {
    try {
        std::unique_ptr<DisplayDriver> display;
        display = std::make_unique<TerminalDriver>();
        Engine engine(std::move(display), std::make_unique<TerminalInput>());

        enginePtr = &engine;
        std::signal(SIGINT, onSignal);

        engine.setApp(std::make_unique<DemoApp>());
        engine.run(30);
    } catch (std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
    return 0;
}
