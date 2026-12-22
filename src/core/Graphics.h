#pragma once

#include "core/Canvas.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>

namespace Graphics {

inline uint8_t clampByte(float v) {
    return static_cast<uint8_t>(std::round(std::clamp(v, 0.0f, 255.0f)));
}

inline Rgb scaleColor(Rgb c, float factor) {
    return {
        clampByte(static_cast<float>(c.r) * factor),
        clampByte(static_cast<float>(c.g) * factor),
        clampByte(static_cast<float>(c.b) * factor)
    };
}

inline Rgb lerpColor(Rgb a, Rgb b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        clampByte(static_cast<float>(a.r) + (static_cast<float>(b.r) - static_cast<float>(a.r)) * t),
        clampByte(static_cast<float>(a.g) + (static_cast<float>(b.g) - static_cast<float>(a.g)) * t),
        clampByte(static_cast<float>(a.b) + (static_cast<float>(b.b) - static_cast<float>(a.b)) * t)
    };
}

inline Rgb hsvToRgb(float h, float s, float v) {
    s = std::clamp(s, 0.0f, 1.0f);
    v = std::clamp(v, 0.0f, 1.0f);
    h = std::fmod(h, 360.0f);
    if (h < 0.0f) h += 360.0f;

    const float c = v * s;
    const float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    const float m = v - c;

    float r = 0.0f, g = 0.0f, b = 0.0f;
    if      (h < 60.0f)  { r = c;    g = x;    b = 0.0f; }
    else if (h < 120.0f) { r = x;    g = c;    b = 0.0f; }
    else if (h < 180.0f) { r = 0.0f; g = c;    b = x;    }
    else if (h < 240.0f) { r = 0.0f; g = x;    b = c;    }
    else if (h < 300.0f) { r = x;    g = 0.0f; b = c;    }
    else                 { r = c;    g = 0.0f; b = x;    }

    return {
        clampByte((r + m) * 255.0f),
        clampByte((g + m) * 255.0f),
        clampByte((b + m) * 255.0f)
    };
}

inline float easeOutCubic(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

template <std::size_t H, typename Shader> requires std::invocable<Shader, int, int>
inline void drawMask(Canvas& canvas, const char* const (&mask)[H], int originX, int originY, Shader&& pixelColor) {
    for (std::size_t y = 0; y < H; ++y) {
        const char* row = mask[y];
        for (int x = 0; row[x] != '\0'; ++x) {
            if (row[x] == '#') {
                canvas.setPixel(originX + x,
                                originY + static_cast<int>(y),
                                pixelColor(x, static_cast<int>(y)));
            }
        }
    }
}

template <std::size_t H>
inline void drawMask(Canvas& canvas, const char* const (&mask)[H], int originX, int originY, Rgb color) {
    drawMask(canvas, mask, originX, originY, [color](int, int) { return color; });
}

} // namespace Graphics
