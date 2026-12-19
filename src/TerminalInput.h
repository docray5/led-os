#pragma once

#include "InputSystem.h"
#include <termios.h>

class TerminalInput : public InputSystem {
public:
    TerminalInput();
    ~TerminalInput() override;

    TerminalInput(const TerminalInput&) = delete;
    TerminalInput& operator=(const TerminalInput&) = delete;

    std::optional<Key> pollKey() override;

private:
    bool readByte(char& out, int timeoutMs);

    termios originalTermios_{};
    bool active_ = false;
};

