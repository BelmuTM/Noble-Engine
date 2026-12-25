#pragma once

#include "KeyMap.h"
#include "MouseButton.h"

#include <glm/vec2.hpp>

#include <bitset>
#include <vector>

namespace Noble {

class IInputListener;

class InputManager {
public:
    InputManager()  = default;
    ~InputManager() = default;

    void resetState();

    void onKeyEvent(Key key, bool pressed);
    void onMouseButtonEvent(MouseButton button, bool pressed);
    void onMouseMoveEvent(double x, double y, double offsetX, double offsetY);
    void onMouseScrollEvent(double offsetX, double offsetY);

    void addListener(IInputListener* listener) { _listeners.push_back(listener); }
    void removeListener(IInputListener* listener) { std::erase(_listeners, listener); }

    [[nodiscard]] const KeyMap& getKeyMap() const noexcept { return _keyMap; }
    void setKeyMap(const KeyMap& keyMap) noexcept { _keyMap = keyMap; }

    [[nodiscard]] bool isHeld(const InputAction action) const {
        return _heldInputs.test(std::to_underlying(action));
    }

    [[nodiscard]] bool isPressed(const InputAction action) const {
        return _pressedInputs.test(std::to_underlying(action));
    }

    [[nodiscard]] bool isReleased(const InputAction action) const {
        return _releasedInputs.test(std::to_underlying(action));
    }

    [[nodiscard]] bool isMouseButtonHeld(const MouseButton button) const {
        return _heldMouseButtons[std::to_underlying(button)];
    }

    [[nodiscard]] glm::vec2 getMousePosition() const noexcept { return _mousePosition; }
    [[nodiscard]] glm::vec2 getMouseDelta() const noexcept { return _mouseDelta; }
    [[nodiscard]] glm::vec2 getMouseScrollDelta() const noexcept { return _scrollDelta; }

private:
    using InputStates = std::bitset<std::to_underlying(InputAction::Count)>;

    KeyMap _keyMap{};

    std::vector<IInputListener*> _listeners{};

    InputStates _heldInputs{};
    InputStates _pressedInputs{};
    InputStates _releasedInputs{};

    std::array<bool, std::to_underlying(MouseButton::Count)> _heldMouseButtons{};

    glm::vec2 _mousePosition{0.0f};
    glm::vec2 _mouseDelta{0.0f};
    glm::vec2 _scrollDelta{0.0f};
};

// TODO: Queue listener events to support multithreading.
class IInputListener {
public:
    explicit IInputListener(InputManager& inputManager) : _inputManager(inputManager) {
        _inputManager.addListener(this);
    }

    virtual ~IInputListener() {
        _inputManager.removeListener(this);
    }

    virtual void onKeyEvent(Key /*key*/, bool /*pressed*/) {}
    virtual void onMouseButtonEvent(MouseButton /*button*/, bool /*pressed*/) {}
    virtual void onMouseMoveEvent(double /*x*/, double /*y*/, double /*offsetX*/, double /*offsetY*/) {}
    virtual void onMouseScrollEvent(double /*offsetX*/, double /*offsetY*/) {}

protected:
    InputManager& _inputManager;
};

} // namespace Noble
