#pragma once

#include <cstdint>

struct Rgb {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

enum class Key {
    Up,
    Down,
    Left,
    Right,
    Space,
    Back,
    Quit
};
