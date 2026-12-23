#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <cstdlib>
#include <deque>
#include <ctime>

class SnakeApp : public PixelApp {
private:
    struct Point {
        int x = 0;
        int y = 0;

        bool operator==(const Point&) const = default;
    };

    static constexpr Point kBody[] = {
        {2, 1}, {3, 1}, {4, 1}, {5, 1},
        {5, 2},
        {5, 3}, {4, 3}, {3, 3}, {2, 3}, {1, 3},
        {1, 4},
        {1, 5},
        {1, 6}, {2, 6}, {3, 6}, {4, 6}
    };

    static constexpr std::size_t kLen = sizeof(kBody) / sizeof(kBody[0]);

    enum class State {
        Playing,
        Dying,
        GameOver
    };
    static constexpr float kMoveDelay = 0.2f;
    static constexpr float kDyingDuration = 0.75f;

    static constexpr Rgb kColorTail{0, 95, 25};
    static constexpr Rgb kColorBody{60, 255, 50};
    static constexpr Rgb kColorHead{180, 255, 70};
    static constexpr Rgb kColorApple{255, 20, 20};

    float t_ = 0;
    float moveTimer_ = 0;

    Point dir_ = Point(0, 0);

    std::deque<Point> body_{};

    Point applePos_;

    std::deque<Point> inputQueue_{};

    State state_ = State::Playing;
    float stateTimer_ = 0.0f;
    
    bool won_ = false;

    void moveBody() {
        Point newHead{body_.front().x + dir_.x, body_.front().y + dir_.y};

        if (newHead.x < 0 || newHead.x >= Canvas::width ||
            newHead.y < 0 || newHead.y >= Canvas::height) {
            enterDying(false);
            return;
        }

        const bool ateApple = newHead == applePos_;

        const std::size_t checkCount = ateApple ? body_.size() : (body_.size() - 1);
        for (std::size_t i = 0; i < checkCount; ++i) {
            if (body_[i] == newHead) {
                enterDying(false);
                return;
            }
        }

        body_.push_front(newHead);

        if (ateApple) {
            if (body_.size() >= static_cast<std::size_t>(Canvas::pixelsCount)) {
                enterDying(true);
                return;
            }
            spawnApple();
        } else {
            body_.pop_back();
        }

    }

    void spawnApple() {
        while (true) {
            bool collision = false;
            applePos_ = Point(rand() % 8, rand() % 8);
            for (auto p : body_)
                if (applePos_.x == p.x && applePos_.y == p.y)
                    collision = true;
            if (!collision)
                break;
        }
    }

    void reset() {
        state_ = State::Playing;
        stateTimer_ = 0.0f;
        moveTimer_ = 0.0f;
        dir_ = {0, 0};
        won_ = false;

        body_.clear();
        body_.push_back(Point{3, 3});
        inputQueue_.clear();
        spawnApple();
    }

    void enterDying(bool didWin) {
        won_ = didWin;
        state_ = State::Dying;
        stateTimer_ = 0.0f;
        inputQueue_.clear();
    }

    bool handlePlayingKey(Key key) {
        Point newDir{};
        bool handled = false;

        if (key == Key::Up)    { newDir = {0, -1}; handled = true; }
        if (key == Key::Down)  { newDir = {0,  1}; handled = true; }
        if (key == Key::Left)  { newDir = {-1, 0}; handled = true; }
        if (key == Key::Right) { newDir = { 1, 0}; handled = true; }

        if (!handled) return false;

        const Point refDir = inputQueue_.empty() ? dir_ : inputQueue_.back();
        const bool isOpposite = (newDir.x == -refDir.x && newDir.y == -refDir.y);
        const bool isSame     = (newDir == refDir);

        if (!isOpposite && !isSame && inputQueue_.size() < 2) {
            if (dir_ == Point{0, 0} && inputQueue_.empty()) {
                moveTimer_ = kMoveDelay;
            }
            inputQueue_.push_back(newDir);
        }
        return true;
    }

    void renderPlaying(Canvas& canvas) const {
        const std::size_t len = body_.size();
        for (std::size_t i = len; i-- > 0;) {
            Rgb color = kColorHead;
            if (i > 0) {
                const float along = 1.0f - (static_cast<float>(i) / static_cast<float>(len));
                color = Graphics::lerpColor(kColorTail, kColorBody, along);
            }
            canvas.setPixel(body_[i].x, body_[i].y, color);
        }

        const float applePulse = 0.65f + 0.35f * std::sin(t_ * 4.5f);
        canvas.setPixel(applePos_.x, applePos_.y, Graphics::scaleColor(kColorApple, applePulse));
    }

    void renderDying(Canvas& canvas) const {
        const bool flashOn = std::sin(stateTimer_ * 25.0f) >= 0.0f;
        const float intensity = flashOn ? 1.0f : 0.12f;

        if (!won_) {
            canvas.setPixel(applePos_.x, applePos_.y, Graphics::scaleColor(kColorApple, 0.25f));
        }

        const Rgb bodyFlash = won_ ? Rgb{60, 255, 80}  : Rgb{255, 25, 15};
        const Rgb headFlash = won_ ? Rgb{255, 230, 60} : Rgb{255, 160, 120};

        for (std::size_t i = body_.size(); i-- > 0;) {
            const Rgb base = (i == 0) ? headFlash : bodyFlash;
            canvas.setPixel(body_[i].x, body_[i].y, Graphics::scaleColor(base, intensity));
        }
    }

    int score() const {
        return body_.empty() ? 0 : static_cast<int>(body_.size()) - 1;
    }

    void renderGameOver(Canvas& canvas) const {
        const std::string scoreText = std::to_string(score());
        const Rgb low  = won_ ? Rgb{40, 220, 70}  : Rgb{255, 55, 20};
        const Rgb high = won_ ? Rgb{255, 240, 80} : Rgb{255, 215, 40};

        Graphics::drawTextCentered(canvas, scoreText, 1, [this, low, high](int x, int /*y*/) {
            const float wave = std::sin(stateTimer_ * 4.0f - static_cast<float>(x) * 0.7f) * 0.5f + 0.5f;
            return Graphics::lerpColor(low, high, wave);
        });

        if (std::sin(stateTimer_ * 5.0f) > 0.0f) {
            canvas.setPixel(3, 7, {120, 120, 120});
            canvas.setPixel(4, 7, {120, 120, 120});
        }
    }

    void playingState(float dt) {
        if (dir_ == Point{0, 0} && inputQueue_.empty()) return;

        moveTimer_ += dt;
        if (moveTimer_ > kMoveDelay) {
            moveTimer_ -= kMoveDelay;
            if (!inputQueue_.empty()) {
                dir_ = inputQueue_.front();
                inputQueue_.pop_front();
            }
            moveBody();
        }
    }

public:
    SnakeApp() {
        srand(time(0));
        reset();
    }

    bool onKey(Key key) override {
        switch (state_) {
            case State::Playing:
                return handlePlayingKey(key);
            case State::Dying:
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
        t_ += dt;

        switch (state_) {
            case State::Playing:
                playingState(dt);
                break;
                
            case State::Dying:
                stateTimer_ += dt;
                if (stateTimer_ >= kDyingDuration) {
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
            case State::Playing: renderPlaying(canvas); break;
            case State::Dying: renderDying(canvas); break;
            case State::GameOver: renderGameOver(canvas); break;
        }
    }

    void drawIcon(Canvas& canvas, float t) const override {
        for (std::size_t i = 0; i < kLen; ++i) {
            const float along = static_cast<float>(i) / static_cast<float>(kLen - 1);
            const float wave = 0.8f + 0.2f * std::sin(t * 5.0f - static_cast<float>(i) * 0.45f);

            Rgb color = Graphics::lerpColor({0, 95, 25}, {60, 255, 50}, along);
            if (i == kLen - 1) {
                color = {180, 255, 70};
            }

            canvas.setPixel(kBody[i].x, kBody[i].y, Graphics::scaleColor(color, wave));
        }

        const float applePulse = 0.65f + 0.35f * std::sin(t * 4.5f);
        canvas.setPixel(6, 6, Graphics::scaleColor({255, 20, 20}, applePulse));
    }

    void onExit() override {
        dir_.x = 0;
        dir_.y = 0;
        inputQueue_.clear();
    }
};
