#pragma once

#include <cstdint>
#include <unordered_map>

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
    ToggleDebugView
};

class KeyMap {
public:
    KeyMap()  = default;
    ~KeyMap() = default;

    void bind(const int key, const InputAction action) noexcept { _keyBindings[key] = action; }

    InputAction getAction(const int key) const {
        const auto boundAction = _keyBindings.find(key);
        return boundAction != _keyBindings.end() ? boundAction->second : InputAction::None;
    }

private:
    std::unordered_map<int, InputAction> _keyBindings{};
};

} // namespace Noble
