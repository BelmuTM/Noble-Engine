#include "CameraFreeFly.h"

#include "Camera.h"

#include <cmath>
#include <array>

namespace Noble {

namespace {

    struct Movement { InputAction action; glm::vec3 direction; };

    constexpr std::array CAMERA_MOVEMENTS{
        Movement{.action = InputAction::MoveForward , .direction = { 1.0f,  0.0f,  0.0f}},
        Movement{.action = InputAction::MoveBackward, .direction = {-1.0f,  0.0f,  0.0f}},
        Movement{.action = InputAction::MoveLeft    , .direction = { 0.0f, -1.0f,  0.0f}},
        Movement{.action = InputAction::MoveRight   , .direction = { 0.0f,  1.0f,  0.0f}},
        Movement{.action = InputAction::MoveUp      , .direction = { 0.0f,  0.0f,  1.0f}},
        Movement{.action = InputAction::MoveDown    , .direction = { 0.0f,  0.0f, -1.0f}},
    };

    constexpr float SPEED_INCREASE = 3.0f;
    constexpr float SPEED_DECREASE = 0.2f;

    constexpr float CAMERA_SMOOTHING = 6.0f;

    constexpr float ROLL_SPEED = 50.0f;

}

void CameraFreeFly::update(const float deltaTime) {

    glm::vec3 velocity{0.0f};

    // Movement
    for (const auto& [input, movement] : CAMERA_MOVEMENTS) {
        if (_inputManager.isHeld(input)) {
            velocity += movement;
        }
    }

    if (glm::length(velocity) > 0.0f) {
        velocity = glm::normalize(velocity);
    }

    float speed = _camera.getSpeed();

    if (_inputManager.isHeld(InputAction::IncreaseSpeed)) {
        speed *= SPEED_INCREASE;
    }

    if (_inputManager.isMouseButtonHeld(MouseButton::Left)) {
        speed *= SPEED_DECREASE;
    }

    velocity *= speed;

    const glm::vec3 currentVelocity  = _camera.getVelocity();
    const glm::vec3 smoothedVelocity = glm::mix(currentVelocity, velocity, 1.0f - std::exp(-CAMERA_SMOOTHING * deltaTime));

    _camera.setVelocity(smoothedVelocity);

    // Yaw / Pitch
    if (_inputManager.isMouseButtonHeld(MouseButton::Right)) {
        const float sensitivity = _camera.getRotationSensitivity();

        const glm::vec2 delta = _inputManager.getMouseDelta();

        _camera.addYaw  (-delta.x * sensitivity);
        _camera.addPitch(-delta.y * sensitivity);
    }

    // Roll
    float roll = 0.0f;

    if (_inputManager.isHeld(InputAction::RollClockwise))     roll += 1.0f;
    if (_inputManager.isHeld(InputAction::RollAntiClockwise)) roll -= 1.0f;

    _camera.addRoll(roll * ROLL_SPEED * deltaTime);

    // FOV
    _camera.addFOV(_inputManager.getMouseScrollDelta().y);

    // Update camera data
    _camera.updateRotationBasis();
    _camera.update(deltaTime);
}

[[nodiscard]] bool CameraFreeFly::requestCursorCapture() const noexcept {
    return _inputManager.isMouseButtonHeld(MouseButton::Right);
}

} // namespace Noble
