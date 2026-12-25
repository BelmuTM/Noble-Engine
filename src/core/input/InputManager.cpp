#include "InputManager.h"

namespace Noble {

void InputManager::resetState() {

    _pressedInputs.reset();
    _releasedInputs.reset();

    _mouseDelta  = {0.0f, 0.0f};
    _scrollDelta = {0.0f, 0.0f};
}

void InputManager::onKeyEvent(const Key key, const bool pressed) {

    const InputAction input = _keyMap.getAction(key);

    if (input != InputAction::None) {

        if (pressed) {

            _heldInputs.set(std::to_underlying(input));
            _pressedInputs.set(std::to_underlying(input));

        } else {

            _heldInputs.reset(std::to_underlying(input));
            _releasedInputs.set(std::to_underlying(input));

        }
    }

    for (auto* listener : _listeners) {
        listener->onKeyEvent(key, pressed);
    }
}

void InputManager::onMouseButtonEvent(const MouseButton button, const bool pressed) {

    _heldMouseButtons[std::to_underlying(button)] = pressed;

    for (auto* listener : _listeners) {
        listener->onMouseButtonEvent(button, pressed);
    }
}

void InputManager::onMouseMoveEvent(const double x, const double y, const double offsetX, const double offsetY) {

    _mousePosition = {x, y};
    _mouseDelta   += glm::vec2(offsetX, offsetY);

    for (auto* listener : _listeners) {
        listener->onMouseMoveEvent(x, y, offsetX, offsetY);
    }
}

void InputManager::onMouseScrollEvent(const double offsetX, const double offsetY) {

    _scrollDelta += glm::vec2(offsetX, offsetY);

    for (auto* listener : _listeners) {
        listener->onMouseScrollEvent(offsetX, offsetY);
    }
}

} // namespace Noble
