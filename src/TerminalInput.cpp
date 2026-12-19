#include "TerminalInput.h"
#include <poll.h>
#include <unistd.h>

TerminalInput::TerminalInput() {
    if (!isatty(STDIN_FILENO)) {
        return;
    }
    if (tcgetattr(STDIN_FILENO, &originalTermios_) == 0) {
        termios raw = originalTermios_;
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0) {
            active_ = true;
        }
    }
}

TerminalInput::~TerminalInput() {
    if (active_) {
        tcsetattr(STDIN_FILENO, TCSANOW, &originalTermios_);
    }
}

bool TerminalInput::readByte(char& out, int timeoutMs) {
    pollfd pfd{};
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;

    if (poll(&pfd, 1, timeoutMs) > 0 && (pfd.revents & POLLIN)) {
        return read(STDIN_FILENO, &out, 1) == 1;
    }
    return false;
}

std::optional<Key> TerminalInput::pollKey() {
    if (!active_) {
        return std::nullopt;
    }

    char c = 0;
    if (!readByte(c, 0)) {
        return std::nullopt;
    }

    if (c == '\x1b') {
        char seq1 = 0;
        char seq2 = 0;
        if (readByte(seq1, 10) && seq1 == '[' && readByte(seq2, 10)) {
            switch (seq2) {
                case 'A': return Key::Up;
                case 'B': return Key::Down;
                case 'C': return Key::Right;
                case 'D': return Key::Left;
                default:  return std::nullopt;
            }
        }
        return Key::Back;
    }

    switch (c) {
        case 'w': case 'W': return Key::Up;
        case 's': case 'S': return Key::Down;
        case 'a': case 'A': return Key::Left;
        case 'd': case 'D': return Key::Right;
        case ' ': case '\n': case '\r': return Key::Space;
        case 127: case '\b': return Key::Back;
        case 'q': case 'Q': return Key::Quit;
        default: return std::nullopt;
    }
}

