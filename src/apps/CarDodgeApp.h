#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

class CarDodgeApp : public PixelApp {
private:
    enum class State {
        Playing,
        Crashing,
        GameOver
    };

    struct Obstacle {
        int lane = 0;
        int y = -1;
        Rgb color{255, 45, 30};
    };

    static constexpr float kBaseStepDelay = 0.32f;
    static constexpr float kMinStepDelay = 0.11f;
    static constexpr float kCrashDuration = 0.75f;

    static constexpr Rgb kRoadDash{45, 45, 58};
    static constexpr Rgb kPlayerFront{130, 235, 255};
    static constexpr Rgb kPlayerRear{20, 110, 255};

    std::mt19937 rng_{std::random_device{}()};
    State state_ = State::Playing;

    int playerLane_ = 1;
    int roadOffset_ = 0;
    int rowsUntilSpawn_ = 2;
    int score_ = 0;

    float stepTimer_ = 0.0f;
    float stateTimer_ = 0.0f;

    std::vector<Obstacle> obstacles_{};

    static int laneToX(int lane) {
        return 1 + lane * 2;
    }

    float currentStepDelay() const {
        return std::max(kMinStepDelay, kBaseStepDelay - static_cast<float>(score_) * 0.008f);
    }

    void reset() {
        state_ = State::Playing;
        playerLane_ = 1;
        roadOffset_ = 0;
        rowsUntilSpawn_ = 2;
        score_ = 0;
        stepTimer_ = 0.0f;
        stateTimer_ = 0.0f;
        obstacles_.clear();
    }

    void enterCrashing() {
        state_ = State::Crashing;
        stateTimer_ = 0.0f;
    }

    bool checkCollision() const {
        for (const Obstacle& obs : obstacles_) {
            if (obs.lane == playerLane_ && obs.y >= 5 && obs.y <= 7) {
                return true;
            }
        }
        return false;
    }

    Rgb randomObstacleColor() {
        static constexpr Rgb kPalette[] = {
            {255, 35, 30},
            {255, 115, 15},
            {230, 30, 140},
            {255, 195, 20}
        };
        std::uniform_int_distribution<std::size_t> dist(0, 3);
        return kPalette[dist(rng_)];
    }

    void spawnWave() {
        std::uniform_int_distribution<int> laneDist(0, 2);
        std::uniform_int_distribution<int> rollDist(0, 99);

        const bool doubleWave = (score_ >= 6) && (rollDist(rng_) < 45);

        if (doubleWave) {
            const int openLane = laneDist(rng_);
            for (int lane = 0; lane < 3; ++lane) {
                if (lane != openLane) {
                    obstacles_.push_back(Obstacle{lane, -1, randomObstacleColor()});
                }
            }
        } else {
            obstacles_.push_back(Obstacle{laneDist(rng_), -1, randomObstacleColor()});
        }
    }

    void step() {
        roadOffset_ = (roadOffset_ + 1) % 3;

        for (Obstacle& obs : obstacles_) {
            ++obs.y;
        }

        auto it = obstacles_.begin();
        while (it != obstacles_.end()) {
            if (it->y >= Canvas::height) {
                ++score_;
                it = obstacles_.erase(it);
            } else {
                ++it;
            }
        }

        if (checkCollision()) {
            enterCrashing();
            return;
        }

        --rowsUntilSpawn_;
        if (rowsUntilSpawn_ <= 0) {
            spawnWave();
            rowsUntilSpawn_ = (score_ >= 10) ? 4 : 5;
        }
    }

    void drawRoad(Canvas& canvas, float dim = 1.0f) const {
        const Rgb dash = Graphics::scaleColor(kRoadDash, dim);
        for (int y = 0; y < Canvas::height; ++y) {
            if (((y - roadOffset_) % 3 + 3) % 3 == 0) {
                canvas.setPixel(0, y, dash);
                canvas.setPixel(Canvas::width - 1, y, dash);
            }
        }
    }

    void drawObstacles(Canvas& canvas, float dim = 1.0f) const {
        for (const Obstacle& obs : obstacles_) {
            const int x = laneToX(obs.lane);
            const Rgb rear  = Graphics::scaleColor(obs.color, 0.55f * dim);
            const Rgb front = Graphics::scaleColor(
                Graphics::lerpColor(obs.color, {255, 240, 140}, 0.35f), dim);

            canvas.setPixel(x,     obs.y,     rear);
            canvas.setPixel(x + 1, obs.y,     rear);
            canvas.setPixel(x,     obs.y + 1, front);
            canvas.setPixel(x + 1, obs.y + 1, front);
        }
    }

    void drawPlayer(Canvas& canvas, Rgb frontColor, Rgb rearColor) const {
        const int x = laneToX(playerLane_);
        canvas.setPixel(x,     6, frontColor);
        canvas.setPixel(x + 1, 6, frontColor);
        canvas.setPixel(x,     7, rearColor);
        canvas.setPixel(x + 1, 7, rearColor);
    }

    void renderPlaying(Canvas& canvas) const {
        drawRoad(canvas);
        drawObstacles(canvas);
        drawPlayer(canvas, kPlayerFront, kPlayerRear);
    }

    void renderCrashing(Canvas& canvas) const {
        drawRoad(canvas, 0.35f);
        drawObstacles(canvas, 0.45f);

        const bool flashOn = std::sin(stateTimer_ * 28.0f) >= 0.0f;
        const Rgb front = flashOn ? Rgb{255, 230, 180} : Rgb{120, 15, 10};
        const Rgb rear  = flashOn ? Rgb{255, 30, 15}   : Rgb{70, 5, 5};
        drawPlayer(canvas, front, rear);
    }

    void renderGameOver(Canvas& canvas) const {
        const std::string scoreText = std::to_string(score_);

        const Rgb low  = (score_ >= 50) ? Rgb{40, 180, 255}
                       : (score_ >= 20) ? Rgb{40, 220, 90}
                                        : Rgb{255, 55, 20};
        const Rgb high = (score_ >= 50) ? Rgb{220, 250, 255}
                       : (score_ >= 20) ? Rgb{120, 245, 255}
                                        : Rgb{255, 210, 40};

        auto shader = [this, low, high](int x, int /*y*/) {
            const float wave = std::sin(stateTimer_ * 4.0f - static_cast<float>(x) * 0.7f) * 0.5f + 0.5f;
            return Graphics::lerpColor(low, high, wave);
        };

        if (Graphics::measureText(scoreText) <= Canvas::width) {
            Graphics::drawTextCentered(canvas, scoreText, 1, shader);
        } else {
            const float originX = static_cast<float>(Canvas::width) - stateTimer_ * 7.5f;
            Graphics::drawScrollingText(canvas, scoreText, originX, 1, shader, 1, true, 5);
        }

        if (std::sin(stateTimer_ * 5.0f) > 0.0f) {
            canvas.setPixel(3, 7, {120, 120, 120});
            canvas.setPixel(4, 7, {120, 120, 120});
        }
    }

public:
    CarDodgeApp() {
        reset();
    }

    void onEnter() override {
        reset();
    }

    bool onKey(Key key) override {
        switch (state_) {
            case State::Playing:
                if (key == Key::Left && playerLane_ > 0) {
                    --playerLane_;
                    if (checkCollision()) enterCrashing();
                    return true;
                }
                if (key == Key::Right && playerLane_ < 2) {
                    ++playerLane_;
                    if (checkCollision()) enterCrashing();
                    return true;
                }
                if (key == Key::Left || key == Key::Right) {
                    return true;
                }
                return false;

            case State::Crashing:
                if (key == Key::Space) {
                    state_ = State::GameOver;
                    stateTimer_ = 0.0f;
                    return true;
                }
                return key != Key::Back;

            case State::GameOver:
                if (key == Key::Space) {
                    reset();
                    return true;
                }
                return false;
        }
        return false;
    }

    void update(float dt) override {
        switch (state_) {
            case State::Playing:
                stepTimer_ += dt;
                if (stepTimer_ >= currentStepDelay()) {
                    stepTimer_ -= currentStepDelay();
                    step();
                }
                break;

            case State::Crashing:
                stateTimer_ += dt;
                if (stateTimer_ >= kCrashDuration) {
                    state_ = State::GameOver;
                    stateTimer_ = 0.0f;
                }
                break;

            case State::GameOver:
                stateTimer_ += dt;
                break;
        }
    }

    void render(Canvas& canvas) override {
        switch (state_) {
            case State::Playing:  renderPlaying(canvas);  break;
            case State::Crashing: renderCrashing(canvas); break;
            case State::GameOver: renderGameOver(canvas); break;
        }
    }

    void drawIcon(Canvas& canvas, float t) const override {
        const int dashOffset = static_cast<int>(t * 5.0f) % 3;
        for (int y = 0; y < Canvas::height; ++y) {
            if (((y - dashOffset) % 3 + 3) % 3 == 0) {
                canvas.setPixel(0, y, kRoadDash);
                canvas.setPixel(Canvas::width - 1, y, kRoadDash);
            }
        }

        const int yLeft  = static_cast<int>(std::fmod(t * 4.5f, 10.0f)) - 1;
        const int yRight = static_cast<int>(std::fmod(t * 4.5f + 5.0f, 10.0f)) - 1;

        canvas.setPixel(1, yLeft,     {160, 25, 20});
        canvas.setPixel(2, yLeft,     {160, 25, 20});
        canvas.setPixel(1, yLeft + 1, {255, 80, 40});
        canvas.setPixel(2, yLeft + 1, {255, 80, 40});

        canvas.setPixel(5, yRight,     {160, 80, 10});
        canvas.setPixel(6, yRight,     {160, 80, 10});
        canvas.setPixel(5, yRight + 1, {255, 165, 35});
        canvas.setPixel(6, yRight + 1, {255, 165, 35});

        const float glow = 0.85f + 0.15f * std::sin(t * 6.0f);
        canvas.setPixel(3, 6, Graphics::scaleColor(kPlayerFront, glow));
        canvas.setPixel(4, 6, Graphics::scaleColor(kPlayerFront, glow));
        canvas.setPixel(3, 7, kPlayerRear);
        canvas.setPixel(4, 7, kPlayerRear);
    }
};

