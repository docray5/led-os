#pragma once

#include "apps/PixelApp.h"
#include "core/Canvas.h"
#include "core/Graphics.h"
#include "core/Types.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <random>

class AmbientApp : public PixelApp {
private:
    enum class Mode {
        Fireplace = 0,
        ChristmasTree,
        Snowfall,
        CandyCane,
        MatrixRain,
        RainbowPlasma,
        TwinklingStars,
        Count
    };

    struct RainDrop {
        float y = 0.0f;
        float speed = 4.0f;
        float length = 4.0f;
    };

    struct Star {
        int x = 0;
        int y = 0;
        float age = 0.0f;
        float lifetime = 3.0f;
        Rgb tint{255, 255, 255};
    };

    struct ShootingStar {
        bool active = false;
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float age = 0.0f;
        float duration = 0.55f;
        float cooldown = 4.0f;
    };

    struct Snowflake {
        float baseX = 0.0f;
        float y = 0.0f;
        float speed = 1.5f;
        float swayAmp = 0.5f;
        float swayFreq = 1.4f;
        float phase = 0.0f;
        float brightness = 1.0f;
    };

    struct Ornament {
        int x = 0;
        int y = 0;
        Rgb color{255, 0, 0};
        float phase = 0.0f;
        float speed = 3.0f;
    };

    static constexpr float kFireStep = 0.075f; // ~13.3 Hz simulation, interpolated to 30 FPS

    std::mt19937 rng_{std::random_device{}()};
    Mode mode_ = Mode::Fireplace; // Tip: switch to Mode::ChristmasTree to launch straight into it

    float t_ = 0.0f;
    float speedScale_ = 1.0f;

    // Fireplace state
    std::array<float, Canvas::pixelsCount> firePrev_{};
    std::array<float, Canvas::pixelsCount> fireCurr_{};
    float fireTimer_ = 0.0f;

    // Matrix Rain state
    std::array<RainDrop, Canvas::width> drops_{};

    // Twinkling Stars state
    std::array<Star, 11> stars_{};
    ShootingStar shooter_{};

    // Winter Snowfall state
    std::array<Snowflake, 10> flakes_{};

    float randFloat(float minVal, float maxVal) {
        std::uniform_real_distribution<float> dist(minVal, maxVal);
        return dist(rng_);
    }

    int randInt(int minVal, int maxVal) {
        std::uniform_int_distribution<int> dist(minVal, maxVal);
        return dist(rng_);
    }

    static void blendOver(Canvas& canvas, int x, int y, Rgb fg, float alpha) {
        if (x < 0 || x >= Canvas::width || y < 0 || y >= Canvas::height) return;
        const Rgb bg = canvas.getPixel(x, y);
        canvas.setPixel(x, y, Graphics::lerpColor(bg, fg, std::clamp(alpha, 0.0f, 1.0f)));
    }

    static Rgb heatToColor(float h) {
        h = std::clamp(h, 0.0f, 1.0f);
        if (h < 0.28f) {
            return Graphics::lerpColor({0, 0, 0}, {150, 12, 0}, h / 0.28f);
        }
        if (h < 0.62f) {
            return Graphics::lerpColor({150, 12, 0}, {255, 95, 0}, (h - 0.28f) / 0.34f);
        }
        if (h < 0.88f) {
            return Graphics::lerpColor({255, 95, 0}, {255, 210, 40}, (h - 0.62f) / 0.26f);
        }
        return Graphics::lerpColor({255, 210, 40}, {255, 250, 215}, (h - 0.88f) / 0.12f);
    }

    void stepFireplace() {
        firePrev_ = fireCurr_;

        for (int y = 0; y < Canvas::height - 1; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const float left   = firePrev_[static_cast<std::size_t>((y + 1) * Canvas::width + std::max(0, x - 1))];
                const float mid    = firePrev_[static_cast<std::size_t>((y + 1) * Canvas::width + x)];
                const float right  = firePrev_[static_cast<std::size_t>((y + 1) * Canvas::width + std::min(Canvas::width - 1, x + 1))];
                const float below2 = (y + 2 < Canvas::height)
                    ? firePrev_[static_cast<std::size_t>((y + 2) * Canvas::width + x)]
                    : mid;

                const float avg = (mid * 2.0f + left + right + below2) / 5.0f;
                const float cool = randFloat(0.05f, 0.19f);
                fireCurr_[static_cast<std::size_t>(y * Canvas::width + x)] = std::max(0.0f, avg - cool);
            }
        }

        const int bottomRow = Canvas::height - 1;
        for (int x = 0; x < Canvas::width; ++x) {
            const bool isEdge = (x == 0 || x == Canvas::width - 1);
            const float spark = isEdge ? randFloat(0.40f, 0.82f) : randFloat(0.65f, 1.0f);
            const std::size_t idx = static_cast<std::size_t>(bottomRow * Canvas::width + x);
            fireCurr_[idx] = firePrev_[idx] * 0.45f + spark * 0.55f;
        }
    }

    void initFireplace() {
        firePrev_.fill(0.0f);
        fireCurr_.fill(0.0f);
        fireTimer_ = 0.0f;
        for (int i = 0; i < 12; ++i) {
            stepFireplace();
        }
    }

    RainDrop makeDrop(bool initialSpread) {
        RainDrop d{};
        d.y = initialSpread ? randFloat(-6.0f, 6.0f) : randFloat(-5.5f, -0.5f);
        d.speed = randFloat(2.8f, 6.2f);
        d.length = randFloat(3.2f, 6.2f);
        return d;
    }

    void initRain() {
        for (RainDrop& drop : drops_) {
            drop = makeDrop(true);
        }
    }

    Snowflake makeFlake(bool initialSpread) {
        Snowflake f{};
        f.baseX = randFloat(0.0f, 7.0f);
        f.y = initialSpread ? randFloat(-1.0f, 6.5f) : randFloat(-2.5f, -0.4f);
        f.speed = randFloat(1.0f, 2.3f);
        f.swayAmp = randFloat(0.25f, 0.75f);
        f.swayFreq = randFloat(1.0f, 2.2f);
        f.phase = randFloat(0.0f, 2.0f * std::numbers::pi_v<float>);
        f.brightness = randFloat(0.6f, 1.0f);
        return f;
    }

    void initSnow() {
        for (Snowflake& flake : flakes_) {
            flake = makeFlake(true);
        }
    }

    Rgb randomStarTint() {
        static constexpr Rgb kTints[] = {
            {255, 255, 255},
            {180, 215, 255},
            {255, 225, 165},
            {155, 240, 255}
        };
        return kTints[static_cast<std::size_t>(randInt(0, 3))];
    }

    void respawnStar(std::size_t index, bool randomStartAge) {
        int sx = 0;
        int sy = 0;
        for (int attempt = 0; attempt < 20; ++attempt) {
            sx = randInt(0, Canvas::width - 1);
            sy = randInt(0, Canvas::height - 1);
            bool occupied = false;
            for (std::size_t i = 0; i < stars_.size(); ++i) {
                if (i != index && stars_[i].x == sx && stars_[i].y == sy) {
                    occupied = true;
                    break;
                }
            }
            if (!occupied) break;
        }

        stars_[index].x = sx;
        stars_[index].y = sy;
        stars_[index].lifetime = randFloat(1.8f, 4.6f);
        stars_[index].age = randomStartAge ? randFloat(0.0f, stars_[index].lifetime) : 0.0f;
        stars_[index].tint = randomStarTint();
    }

    void initStars() {
        for (std::size_t i = 0; i < stars_.size(); ++i) {
            respawnStar(i, true);
        }
        shooter_.active = false;
        shooter_.cooldown = randFloat(2.5f, 5.5f);
    }

    void updateFireplace(float dt) {
        fireTimer_ += dt;
        while (fireTimer_ >= kFireStep) {
            fireTimer_ -= kFireStep;
            stepFireplace();
        }
    }

    void updateRain(float dt) {
        for (RainDrop& drop : drops_) {
            drop.y += drop.speed * dt;
            if (drop.y - drop.length > static_cast<float>(Canvas::height) + 0.5f) {
                drop = makeDrop(false);
            }
        }
    }

    void updateSnow(float dt) {
        for (Snowflake& flake : flakes_) {
            flake.y += flake.speed * dt;
            if (flake.y > 7.2f) {
                flake = makeFlake(false);
            }
        }
    }

    void updateStars(float dt) {
        for (std::size_t i = 0; i < stars_.size(); ++i) {
            stars_[i].age += dt;
            if (stars_[i].age >= stars_[i].lifetime) {
                respawnStar(i, false);
            }
        }

        if (shooter_.active) {
            shooter_.age += dt;
            shooter_.x += shooter_.vx * dt;
            shooter_.y += shooter_.vy * dt;
            if (shooter_.age >= shooter_.duration) {
                shooter_.active = false;
                shooter_.cooldown = randFloat(3.5f, 7.5f);
            }
        } else {
            shooter_.cooldown -= dt;
            if (shooter_.cooldown <= 0.0f) {
                const bool leftToRight = (randInt(0, 1) == 0);
                shooter_.active = true;
                shooter_.age = 0.0f;
                shooter_.duration = 0.55f;
                shooter_.x = leftToRight ? -0.5f : 7.5f;
                shooter_.y = randFloat(0.0f, 3.0f);
                shooter_.vx = leftToRight ? 15.0f : -15.0f;
                shooter_.vy = randFloat(6.0f, 9.5f);
            }
        }
    }

    void renderFireplace(Canvas& canvas) const {
        const float alpha = std::clamp(fireTimer_ / kFireStep, 0.0f, 1.0f);
        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const std::size_t idx = static_cast<std::size_t>(y * Canvas::width + x);
                const float h = firePrev_[idx] + (fireCurr_[idx] - firePrev_[idx]) * alpha;
                canvas.setPixel(x, y, heatToColor(h));
            }
        }
    }

    void renderChristmasTree(Canvas& canvas) const {
        // 1. Dark winter night sky
        for (int y = 0; y < Canvas::height; ++y) {
            const float rowFrac = static_cast<float>(y) / static_cast<float>(Canvas::height - 1);
            const Rgb sky = Graphics::lerpColor({2, 5, 18}, {5, 11, 28}, rowFrac);
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, sky);
            }
        }

        // 2. Subtle background snowfall behind the tree
        for (std::size_t i = 0; i < 6; ++i) {
            const Snowflake& flake = flakes_[i];
            const int fx = static_cast<int>(std::round(
                flake.baseX + std::sin(t_ * flake.swayFreq + flake.phase) * flake.swayAmp));
            const int fy = static_cast<int>(std::floor(flake.y));
            blendOver(canvas, fx, fy, {170, 205, 255}, 0.45f * flake.brightness);
        }

        // 3. Snowy ground + brown trunk on row 7
        for (int x = 0; x < Canvas::width; ++x) {
            canvas.setPixel(x, 7, {135, 170, 210});
        }
        canvas.setPixel(3, 7, {115, 55, 18});
        canvas.setPixel(4, 7, {115, 55, 18});

        // 4. Layered pine foliage (rows 1..6)
        static constexpr const char* kTreeMask[6] = {
            "...##...",
            "..####..",
            "..####..",
            ".######.",
            ".######.",
            "########"
        };
        Graphics::drawMask(canvas, kTreeMask, 0, 1, [this](int x, int y) {
            const float depth = static_cast<float>(y) / 5.0f;
            const float shimmer = 0.88f + 0.12f * std::sin(t_ * 2.0f + static_cast<float>(x + y));
            const Rgb pine = Graphics::lerpColor({16, 125, 32}, {8, 72, 22}, depth);
            return Graphics::scaleColor(pine, shimmer);
        });

        // 5. Twinkling multicolor ornaments
        static constexpr Ornament kOrnaments[] = {
            {3, 2, {255, 25, 25},   0.0f, 3.2f}, // Red
            {4, 3, {255, 215, 35},  1.4f, 2.7f}, // Gold
            {2, 4, {45, 190, 255},  2.6f, 3.6f}, // Ice Blue
            {5, 4, {255, 30, 30},   3.9f, 2.9f}, // Red
            {3, 5, {245, 55, 210},  5.0f, 3.4f}, // Magenta
            {1, 6, {255, 200, 30},  0.8f, 3.1f}, // Gold
            {4, 6, {255, 30, 25},   2.1f, 2.8f}, // Red
            {6, 6, {60, 210, 255},  4.4f, 3.5f}  // Ice Blue
        };
        for (const Ornament& orn : kOrnaments) {
            const float wave = 0.5f + 0.5f * std::sin(t_ * orn.speed + orn.phase);
            const float glow = wave * wave; // Crisp warm twinkle
            const Rgb base = canvas.getPixel(orn.x, orn.y);
            canvas.setPixel(orn.x, orn.y, Graphics::lerpColor(base, orn.color, 0.25f + 0.75f * glow));
        }

        // 6. Pulsing golden star topper on row 0
        const float starPulse = 0.72f + 0.28f * std::sin(t_ * 4.5f);
        const Rgb starColor = Graphics::lerpColor({255, 185, 20}, {255, 250, 190}, starPulse);
        canvas.setPixel(3, 0, starColor);
        canvas.setPixel(4, 0, starColor);
    }

    void renderSnowfall(Canvas& canvas) const {
        // Cozy winter night gradient
        for (int y = 0; y < Canvas::height; ++y) {
            const float rowFrac = static_cast<float>(y) / static_cast<float>(Canvas::height - 1);
            const Rgb sky = Graphics::lerpColor({3, 8, 28}, {10, 24, 60}, rowFrac);
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, sky);
            }
        }

        // Soft snowbank along the bottom + small corner drifts
        for (int x = 0; x < Canvas::width; ++x) {
            const float glint = 0.85f + 0.15f * std::sin(t_ * 2.2f + static_cast<float>(x) * 1.1f);
            canvas.setPixel(x, 7, Graphics::scaleColor({175, 210, 245}, glint));
        }
        blendOver(canvas, 0, 6, {165, 200, 240}, 0.75f);
        blendOver(canvas, 1, 6, {165, 200, 240}, 0.35f);
        blendOver(canvas, 6, 6, {165, 200, 240}, 0.35f);
        blendOver(canvas, 7, 6, {165, 200, 240}, 0.75f);

        // Smooth bilinear sub-pixel snowflakes
        for (const Snowflake& flake : flakes_) {
            const float fx = flake.baseX + std::sin(t_ * flake.swayFreq + flake.phase) * flake.swayAmp;
            const float fy = flake.y;
            if (fy > 6.5f) continue;

            const int x0 = static_cast<int>(std::floor(fx));
            const int y0 = static_cast<int>(std::floor(fy));
            const float wx = fx - static_cast<float>(x0);
            const float wy = fy - static_cast<float>(y0);

            const Rgb flakeColor = Graphics::lerpColor({175, 220, 255}, {255, 255, 255}, flake.brightness);
            blendOver(canvas, x0,     y0,     flakeColor, (1.0f - wx) * (1.0f - wy) * flake.brightness);
            blendOver(canvas, x0 + 1, y0,     flakeColor, wx          * (1.0f - wy) * flake.brightness);
            blendOver(canvas, x0,     y0 + 1, flakeColor, (1.0f - wx) * wy          * flake.brightness);
            blendOver(canvas, x0 + 1, y0 + 1, flakeColor, wx          * wy          * flake.brightness);
        }
    }

    void renderCandyCane(Canvas& canvas) const {
        // Smooth diagonal peppermint red, warm white, and pine-green stripes
        static constexpr Rgb kRed{255, 16, 22};
        static constexpr Rgb kWhite{245, 232, 215};
        static constexpr Rgb kGreen{18, 205, 50};

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                float p = (static_cast<float>(x + y) / 6.0f) - t_ * 0.42f;
                p -= std::floor(p); // Wrap cleanly into [0.0, 1.0)

                Rgb color = kRed;
                if (p < 0.36f) {
                    color = kRed;
                } else if (p < 0.44f) {
                    color = Graphics::lerpColor(kRed, kWhite, (p - 0.36f) / 0.08f);
                } else if (p < 0.72f) {
                    color = kWhite;
                } else if (p < 0.78f) {
                    color = Graphics::lerpColor(kWhite, kGreen, (p - 0.72f) / 0.06f);
                } else if (p < 0.92f) {
                    color = kGreen;
                } else {
                    color = Graphics::lerpColor(kGreen, kRed, (p - 0.92f) / 0.08f);
                }

                // Subtle festive sparkle sheen
                const float sheen = 0.85f + 0.15f * std::sin(t_ * 3.5f + static_cast<float>(x - y) * 0.8f);
                canvas.setPixel(x, y, Graphics::scaleColor(color, sheen));
            }
        }
    }

    void renderRain(Canvas& canvas) const {
        for (int x = 0; x < Canvas::width; ++x) {
            const RainDrop& drop = drops_[static_cast<std::size_t>(x)];
            for (int y = 0; y < Canvas::height; ++y) {
                const float dist = drop.y - static_cast<float>(y);
                if (dist >= -0.7f && dist < 0.7f) {
                    const float headGlow = 1.0f - std::fabs(dist) / 0.7f;
                    const Rgb c = Graphics::lerpColor({30, 220, 70}, {225, 255, 230}, headGlow);
                    canvas.setPixel(x, y, Graphics::scaleColor(c, 0.55f + 0.45f * headGlow));
                } else if (dist >= 0.7f && dist <= drop.length) {
                    const float fade = 1.0f - (dist - 0.7f) / std::max(0.5f, drop.length - 0.7f);
                    const float shimmer = 0.78f + 0.22f * std::sin(t_ * 9.0f + static_cast<float>(x * 3 + y * 7));
                    canvas.setPixel(x, y, Graphics::scaleColor({15, 235, 55}, fade * fade * shimmer));
                }
            }
        }
    }

    void renderPlasma(Canvas& canvas) const {
        const float cx = 3.5f + 2.0f * std::sin(t_ * 0.65f);
        const float cy = 3.5f + 2.0f * std::cos(t_ * 0.55f);

        for (int y = 0; y < Canvas::height; ++y) {
            for (int x = 0; x < Canvas::width; ++x) {
                const float fx = static_cast<float>(x);
                const float fy = static_cast<float>(y);

                const float v1 = std::sin(fx * 0.55f + t_ * 1.4f);
                const float v2 = std::cos(fy * 0.55f - t_ * 1.1f);
                const float v3 = std::sin((fx + fy) * 0.40f + t_ * 0.9f);
                const float v4 = std::sin(std::hypot(fx - cx, fy - cy) * 0.85f - t_ * 1.8f);

                const float hue = (v1 + v2 + v3 + v4) * 45.0f + t_ * 28.0f;
                const float val = 0.65f + 0.35f * (0.5f + 0.5f * std::sin((v1 + v4) * 1.5f));
                canvas.setPixel(x, y, Graphics::hsvToRgb(hue, 0.92f, val));
            }
        }
    }

    void renderStars(Canvas& canvas) const {
        for (int y = 0; y < Canvas::height; ++y) {
            const float rowFrac = static_cast<float>(y) / static_cast<float>(Canvas::height - 1);
            const Rgb bg = Graphics::lerpColor({3, 6, 22}, {7, 15, 40}, rowFrac);
            for (int x = 0; x < Canvas::width; ++x) {
                canvas.setPixel(x, y, bg);
            }
        }

        for (const Star& star : stars_) {
            const float phase = std::clamp(star.age / star.lifetime, 0.0f, 1.0f);
            const float s = std::sin(std::numbers::pi_v<float> * phase);
            const float intensity = s * s;

            const Rgb bg = canvas.getPixel(star.x, star.y);
            canvas.setPixel(star.x, star.y, Graphics::lerpColor(bg, star.tint, intensity));
        }

        if (shooter_.active) {
            const float lifeFade = 1.0f - std::clamp(shooter_.age / shooter_.duration, 0.0f, 1.0f);
            for (int seg = 0; seg < 3; ++seg) {
                const float back = static_cast<float>(seg) * 0.055f;
                const int sx = static_cast<int>(std::round(shooter_.x - shooter_.vx * back));
                const int sy = static_cast<int>(std::round(shooter_.y - shooter_.vy * back));
                const float segIntensity = lifeFade * (1.0f - static_cast<float>(seg) * 0.32f);
                blendOver(canvas, sx, sy, {235, 248, 255}, segIntensity);
            }
        }
    }

    void cycleMode(int delta) {
        const int count = static_cast<int>(Mode::Count);
        const int next = (static_cast<int>(mode_) + delta % count + count) % count;
        mode_ = static_cast<Mode>(next);
    }

public:
    AmbientApp() {
        initFireplace();
        initRain();
        initSnow();
        initStars();
    }

    bool onKey(Key key) override {
        if (key == Key::Space || key == Key::Right) {
            cycleMode(1);
            return true;
        }
        if (key == Key::Left) {
            cycleMode(-1);
            return true;
        }
        if (key == Key::Up) {
            speedScale_ = std::min(2.0f, speedScale_ + 0.2f);
            return true;
        }
        if (key == Key::Down) {
            speedScale_ = std::max(0.4f, speedScale_ - 0.2f);
            return true;
        }
        return false;
    }

    void update(float dt) override {
        const float scaledDt = dt * speedScale_;
        t_ += scaledDt;

        switch (mode_) {
            case Mode::Fireplace:      updateFireplace(scaledDt); break;
            case Mode::ChristmasTree:  updateSnow(scaledDt);      break;
            case Mode::Snowfall:       updateSnow(scaledDt);      break;
            case Mode::CandyCane:      break;
            case Mode::MatrixRain:     updateRain(scaledDt);      break;
            case Mode::RainbowPlasma:  break;
            case Mode::TwinklingStars: updateStars(scaledDt);     break;
            case Mode::Count:          break;
        }
    }

    void render(Canvas& canvas) override {
        switch (mode_) {
            case Mode::Fireplace:      renderFireplace(canvas);     break;
            case Mode::ChristmasTree:  renderChristmasTree(canvas); break;
            case Mode::Snowfall:       renderSnowfall(canvas);      break;
            case Mode::CandyCane:      renderCandyCane(canvas);     break;
            case Mode::MatrixRain:     renderRain(canvas);          break;
            case Mode::RainbowPlasma:  renderPlasma(canvas);        break;
            case Mode::TwinklingStars: renderStars(canvas);         break;
            case Mode::Count:          break;
        }
    }

    void drawIcon(Canvas& canvas, float t) const override {
        for (int y = 2; y <= 6; ++y) {
            const float heightFrac = static_cast<float>(6 - y) / 4.0f;
            const float sway = 0.4f * std::sin(t * 5.2f + static_cast<float>(y) * 0.9f) * heightFrac;
            const float centerX = 3.5f + sway;
            const float halfWidth = 2.1f - heightFrac * 1.45f;

            for (int x = 1; x <= 6; ++x) {
                const float dist = std::fabs(static_cast<float>(x) - centerX);
                if (dist < halfWidth) {
                    const float core = 1.0f - (dist / halfWidth);
                    const float flicker = 0.85f + 0.15f * std::sin(t * 9.0f - static_cast<float>(y) * 1.3f);
                    const float heat = std::clamp((core * 0.75f + (1.0f - heightFrac) * 0.45f) * flicker, 0.0f, 1.0f);
                    canvas.setPixel(x, y, heatToColor(heat));
                }
            }
        }

        const float s1 = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(t * 3.4f));
        const float s2 = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(t * 4.1f + 2.1f));
        const float s3 = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(t * 3.0f + 4.2f));
        canvas.setPixel(1, 1, Graphics::scaleColor({150, 215, 255}, s1));
        canvas.setPixel(6, 1, Graphics::scaleColor({255, 235, 170}, s2));
        canvas.setPixel(6, 3, Graphics::scaleColor({150, 240, 255}, s3));
    }
};

