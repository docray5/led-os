#include "Engine.h"

#include <chrono>
#include <thread>

Engine::Engine(std::unique_ptr<DisplayDriver> display,
               std::unique_ptr<InputSystem> input)
    : display_(std::move(display)), input_(std::move(input)) {}

void Engine::setApp(std::unique_ptr<PixelApp> app) {
    if (currentApp_) currentApp_->onExit();
    currentApp_ = std::move(app);
    if (currentApp_) currentApp_->onEnter();
}

void Engine::run(int fps) {
    using clock = std::chrono::steady_clock;
    auto frameTime = std::chrono::milliseconds(1000 / fps);
    auto last = clock::now();
    running_ = true;

    while (running_) {
        auto now = clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        last = now;

        while (auto key = input_->pollKey()) {
            if (*key == Key::Quit) {
                running_ = false;
                break;
            }
            if (currentApp_) currentApp_->onKey(*key);
        }
        if (!running_) break;

        if (currentApp_) {
            currentApp_->update(dt);
            canvas_.clear();
            currentApp_->render(canvas_);
        }
        display_->render(canvas_);

        std::this_thread::sleep_until(now + frameTime);
    }

    if (currentApp_) currentApp_->onExit();
    canvas_.clear();
    display_->render(canvas_);
}

void Engine::stop() {
    running_.store(false);
}
