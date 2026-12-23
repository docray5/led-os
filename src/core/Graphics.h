#pragma once

#include "core/Canvas.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>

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

// ============================================================================
// 3x5 Pixel Font & Scrolling Text Engine
// ============================================================================

inline constexpr int kFontHeight = 5;

struct Glyph {
    uint8_t width;
    std::array<uint8_t, 5> rows;
};

constexpr Glyph getGlyph(char raw) {
    if (raw >= 'a' && raw <= 'z') {
        raw = static_cast<char>(raw - 'a' + 'A');
    }

    switch (raw) {
        // Digits 0-9
        case '0': return {3, {0b111, 0b101, 0b101, 0b101, 0b111}};
        case '1': return {3, {0b010, 0b110, 0b010, 0b010, 0b111}};
        case '2': return {3, {0b111, 0b001, 0b111, 0b100, 0b111}};
        case '3': return {3, {0b111, 0b001, 0b111, 0b001, 0b111}};
        case '4': return {3, {0b101, 0b101, 0b111, 0b001, 0b001}};
        case '5': return {3, {0b111, 0b100, 0b111, 0b001, 0b111}};
        case '6': return {3, {0b111, 0b100, 0b111, 0b101, 0b111}};
        case '7': return {3, {0b111, 0b001, 0b010, 0b010, 0b010}};
        case '8': return {3, {0b111, 0b101, 0b111, 0b101, 0b111}};
        case '9': return {3, {0b111, 0b101, 0b111, 0b001, 0b111}};

        // Letters A-Z
        case 'A': return {3, {0b010, 0b101, 0b111, 0b101, 0b101}};
        case 'B': return {3, {0b110, 0b101, 0b110, 0b101, 0b110}};
        case 'C': return {3, {0b111, 0b100, 0b100, 0b100, 0b111}};
        case 'D': return {3, {0b110, 0b101, 0b101, 0b101, 0b110}};
        case 'E': return {3, {0b111, 0b100, 0b110, 0b100, 0b111}};
        case 'F': return {3, {0b111, 0b100, 0b110, 0b100, 0b100}};
        case 'G': return {3, {0b111, 0b100, 0b100, 0b101, 0b111}};
        case 'H': return {3, {0b101, 0b101, 0b111, 0b101, 0b101}};
        case 'I': return {3, {0b111, 0b010, 0b010, 0b010, 0b111}};
        case 'J': return {3, {0b001, 0b001, 0b001, 0b101, 0b010}};
        case 'K': return {3, {0b101, 0b101, 0b110, 0b101, 0b101}};
        case 'L': return {3, {0b100, 0b100, 0b100, 0b100, 0b111}};
        case 'M': return {3, {0b101, 0b111, 0b101, 0b101, 0b101}};
        case 'N': return {3, {0b110, 0b101, 0b101, 0b101, 0b101}};
        case 'O': return {3, {0b010, 0b101, 0b101, 0b101, 0b010}};
        case 'P': return {3, {0b110, 0b101, 0b110, 0b100, 0b100}};
        case 'Q': return {3, {0b010, 0b101, 0b101, 0b111, 0b001}};
        case 'R': return {3, {0b110, 0b101, 0b110, 0b101, 0b101}};
        case 'S': return {3, {0b011, 0b100, 0b010, 0b001, 0b110}};
        case 'T': return {3, {0b111, 0b010, 0b010, 0b010, 0b010}};
        case 'U': return {3, {0b101, 0b101, 0b101, 0b101, 0b111}};
        case 'V': return {3, {0b101, 0b101, 0b101, 0b101, 0b010}};
        case 'W': return {3, {0b101, 0b101, 0b101, 0b111, 0b101}};
        case 'X': return {3, {0b101, 0b101, 0b010, 0b101, 0b101}};
        case 'Y': return {3, {0b101, 0b101, 0b010, 0b010, 0b010}};
        case 'Z': return {3, {0b111, 0b001, 0b010, 0b100, 0b111}};

        // Compact punctuation
        case ' ':  return {2, {0b00,  0b00,  0b00,  0b00,  0b00 }};
        case ':':  return {1, {0b0,   0b1,   0b0,   0b1,   0b0  }};
        case '.':  return {1, {0b0,   0b0,   0b0,   0b0,   0b1  }};
        case '!':  return {1, {0b1,   0b1,   0b1,   0b0,   0b1  }};
        case '\'': return {1, {0b1,   0b1,   0b0,   0b0,   0b0  }};
        case ',':  return {2, {0b00,  0b00,  0b00,  0b01,  0b10 }};
        case '-':  return {2, {0b00,  0b00,  0b11,  0b00,  0b00 }};
        case '(':  return {2, {0b01,  0b10,  0b10,  0b10,  0b01 }};
        case ')':  return {2, {0b10,  0b01,  0b01,  0b01,  0b10 }};
        case '+':  return {3, {0b000, 0b010, 0b111, 0b010, 0b000}};
        case '=':  return {3, {0b000, 0b111, 0b000, 0b111, 0b000}};
        case '/':  return {3, {0b001, 0b001, 0b010, 0b100, 0b100}};
        case '?':  return {3, {0b110, 0b001, 0b010, 0b000, 0b010}};
        case '<':  return {3, {0b001, 0b010, 0b100, 0b010, 0b001}};
        case '>':  return {3, {0b100, 0b010, 0b001, 0b010, 0b100}};
        case '%':  return {3, {0b101, 0b001, 0b010, 0b100, 0b101}};
        case '#':  return {3, {0b101, 0b111, 0b101, 0b111, 0b101}};
        case '_':  return {3, {0b000, 0b000, 0b000, 0b000, 0b111}};
        case '*':  return {3, {0b000, 0b101, 0b010, 0b101, 0b000}};

        default:   return {2, {0b00,  0b00,  0b00,  0b00,  0b00 }};
    }
}

inline int measureText(std::string_view text, int spacing = 1) {
    if (text.empty()) return 0;

    int total = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i > 0) total += spacing;
        total += static_cast<int>(getGlyph(text[i]).width);
    }
    return total;
}

inline bool sampleTextBit(std::string_view text, int tx, int ty, int spacing = 1) {
    if (ty < 0 || ty >= kFontHeight || tx < 0 || text.empty()) {
        return false;
    }

    int cursor = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const Glyph g = getGlyph(text[i]);
        const int gw = static_cast<int>(g.width);
        if (tx < cursor + gw) {
            const int localX = tx - cursor;
            const uint8_t rowBits = g.rows[static_cast<std::size_t>(ty)];
            const uint8_t mask = static_cast<uint8_t>(1u << (gw - 1 - localX));
            return (rowBits & mask) != 0;
        }
        cursor += gw + spacing;
        if (tx < cursor) {
            return false;
        }
    }
    return false;
}

template <typename Shader> requires std::invocable<Shader, int, int>
inline int drawChar(Canvas& canvas, char c, int originX, int originY, Shader&& pixelColor) {
    const Glyph g = getGlyph(c);
    const int gw = static_cast<int>(g.width);

    for (int y = 0; y < kFontHeight; ++y) {
        const uint8_t rowBits = g.rows[static_cast<std::size_t>(y)];
        for (int x = 0; x < gw; ++x) {
            const uint8_t mask = static_cast<uint8_t>(1u << (gw - 1 - x));
            if ((rowBits & mask) != 0) {
                const int px = originX + x;
                const int py = originY + y;
                canvas.setPixel(px, py, pixelColor(px, py));
            }
        }
    }
    return gw;
}

inline int drawChar(Canvas& canvas, char c, int originX, int originY, Rgb color) {
    return drawChar(canvas, c, originX, originY, [color](int, int) { return color; });
}

template <typename Shader> requires std::invocable<Shader, int, int>
inline void drawText(Canvas& canvas,
                     std::string_view text,
                     int originX,
                     int originY,
                     Shader&& pixelColor,
                     int spacing = 1) {
    int cursor = originX;
    for (char c : text) {
        cursor += drawChar(canvas, c, cursor, originY, pixelColor) + spacing;
    }
}

inline void drawText(Canvas& canvas, std::string_view text, int originX, int originY, Rgb color, int spacing = 1) {
    drawText(canvas, text, originX, originY, [color](int, int) { return color; }, spacing);
}

template <typename Shader> requires std::invocable<Shader, int, int>
inline void drawTextCentered(Canvas& canvas,
                             std::string_view text,
                             int originY,
                             Shader&& pixelColor,
                             int spacing = 1) {
    const int width = measureText(text, spacing);
    const int originX = (Canvas::width - width) / 2;
    drawText(canvas, text, originX, originY, pixelColor, spacing);
}

inline void drawTextCentered(Canvas& canvas, std::string_view text, int originY, Rgb color, int spacing = 1) {
    drawTextCentered(canvas, text, originY, [color](int, int) { return color; }, spacing);
}

// Smooth sub-pixel horizontal text scroller.
// `originX` is the floating-point X position of the text's left edge on the canvas
// (e.g., `Canvas::width - scrollPos` starts cleanly off the right edge).
// Shader receives screen-space (px, py) coordinates and blends over the existing canvas.
template <typename Shader> requires std::invocable<Shader, int, int>
inline void drawScrollingText(Canvas& canvas,
                              std::string_view text,
                              float originX,
                              int originY,
                              Shader&& pixelColor,
                              int spacing = 1,
                              bool loop = true,
                              int loopGap = Canvas::width) {
    const int textW = measureText(text, spacing);
    if (textW <= 0) return;

    const int period = textW + std::max(1, loopGap);

    auto sampleWrapped = [&](int sx, int ty) -> bool {
        if (loop) {
            sx = ((sx % period) + period) % period;
        }
        return sampleTextBit(text, sx, ty, spacing);
    };

    for (int ty = 0; ty < kFontHeight; ++ty) {
        const int py = originY + ty;
        if (py < 0 || py >= Canvas::height) continue;

        for (int px = 0; px < Canvas::width; ++px) {
            const float sx = static_cast<float>(px) - originX;
            const int x0 = static_cast<int>(std::floor(sx));
            const float frac = sx - static_cast<float>(x0);

            const bool b0 = sampleWrapped(x0, ty);
            const bool b1 = (frac > 0.001f) ? sampleWrapped(x0 + 1, ty) : false;

            const float coverage = (b0 ? (1.0f - frac) : 0.0f) + (b1 ? frac : 0.0f);
            if (coverage > 0.001f) {
                const Rgb fg = pixelColor(px, py);
                const Rgb bg = canvas.getPixel(px, py);
                canvas.setPixel(px, py, lerpColor(bg, fg, coverage));
            }
        }
    }
}

inline void drawScrollingText(Canvas& canvas,
                              std::string_view text,
                              float originX,
                              int originY,
                              Rgb color,
                              int spacing = 1,
                              bool loop = true,
                              int loopGap = Canvas::width) {
    drawScrollingText(canvas, text, originX, originY, [color](int, int) { return color; }, spacing, loop, loopGap);
}

} // namespace Graphics
