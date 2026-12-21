#include "Engine.h"

#include <chrono>
#include <memory>
#include <thread>

Engine::Engine(std::unique_ptr<DisplayDriver> display,
               std::unique_ptr<InputSystem> input)
    : display_(std::move(display)),
      input_(std::move(input)),
      menuApp_(std::make_unique<MenuApp>(
          [this](std::size_t appIndex) {
              if (appIndex >= apps_.size()) return;
              setApp(apps_[appIndex].get());
          },
          apps_)) {
    activeApp_ = menuApp_.get();
}

void Engine::setApp(PixelApp* app) {
    if (!app || activeApp_ == app) return;
    if (activeApp_) activeApp_->onExit();
    activeApp_ = app;
    activeApp_->onEnter();
}

void Engine::addApp(std::unique_ptr<PixelApp> app) {
    if (!app) return;
    apps_.push_back(std::move(app));
}

void Engine::run(int fps) {
    using clock = std::chrono::steady_clock;
    auto frameTime = std::chrono::milliseconds(1000 / fps);
    auto last = clock::now();
    running_ = true;

    while (running_) {
        auto now = clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        dt = std::clamp(dt, 0.0f, 0.1f);
        last = now;

        while (auto key = input_->pollKey()) {
            if (*key == Key::Quit) {
                running_ = false;
                break;
            }
            if (activeApp_) {
                bool handled = activeApp_->onKey(*key);
                if (!handled && *key == Key::Back && activeApp_ != menuApp_.get()) {
                    setApp(menuApp_.get());
                }
            }
        }
        if (!running_) break;

        if (activeApp_) {
            activeApp_->update(dt);
            canvas_.clear();
            activeApp_->render(canvas_);
        }
        display_->render(canvas_);

        std::this_thread::sleep_until(now + frameTime);
    }

    if (activeApp_) activeApp_->onExit();
    canvas_.clear();
    display_->render(canvas_);
}

void Engine::stop() {
    running_.store(false);
}
