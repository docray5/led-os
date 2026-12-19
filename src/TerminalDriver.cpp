#include "TerminalDriver.h"
#include <iostream>
#include <string>

TerminalDriver::~TerminalDriver() {
    if (initialized_) {
        std::cout << "\x1b[0m\x1b[?25h\n" << std::flush;
    }
}

void TerminalDriver::setBrightness(uint8_t brightness) {
    brightness_ = brightness;
}

void TerminalDriver::render(const Canvas& canvas) {
    std::string frame;
    frame.reserve(2048);

    if (!initialized_) {
        frame += "\x1b[2J\x1b[?25l";
        initialized_ = true;
    }

    frame += "\x1b[H";
    frame += "+----------------+\n";

    for (int y = 0; y < Canvas::height; ++y) {
        frame += '|';
        for (int x = 0; x < Canvas::width; ++x) {
            const Rgb px = canvas.getPixel(x, y);
            const int r = (static_cast<int>(px.r) * brightness_) / 255;
            const int g = (static_cast<int>(px.g) * brightness_) / 255;
            const int b = (static_cast<int>(px.b) * brightness_) / 255;

            frame += "\x1b[38;2;";
            frame += std::to_string(r);
            frame += ';';
            frame += std::to_string(g);
            frame += ';';
            frame += std::to_string(b);
            frame += "m██";
        }
        frame += "\x1b[0m|\n";
    }

    frame += "+----------------+\n";
    frame += "Arrows/WASD: move | Space: mode | q: quit\n";

    std::cout << frame << std::flush;
}

