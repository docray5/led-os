#pragma once

#include "Types.h"
#include <optional>

class InputSystem {
    public:
        virtual ~InputSystem() = default;
        virtual std::optional<Key> pollKey() = 0;
};
