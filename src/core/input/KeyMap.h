#pragma once

#include "Key.h"

#include <cstdint>
#include <array>
#include <utility>

namespace Noble {

enum class InputAction : std::uint8_t {
    None = 0,

    MoveForward,
    MoveBackward,
    MoveLeft,
    MoveRight,
    MoveUp,
    MoveDown,
    RollClockwise,
    RollAntiClockwise,
    IncreaseSpeed,
    ToggleDebugView,

    Count
};

class KeyMap {
public:
    KeyMap()  = default;
    ~KeyMap() = default;

    void bind(const Key key, const InputAction action) noexcept {
        _keyBindings[std::to_underlying(key)] = action;
    }

    [[nodiscard]] InputAction getAction(const Key key) const {
        return _keyBindings[std::to_underlying(key)];
    }

private:
    std::array<InputAction, std::to_underlying(Key::Count)> _keyBindings{};
};

} // namespace Noble
