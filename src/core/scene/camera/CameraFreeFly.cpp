#include "CameraFreeFly.h"

#include "Camera.h"

namespace Noble {

CameraFreeFly::CameraFreeFly(Camera& camera, InputManager& inputManager, GLFWwindow* window)
    : ICameraBehavior(camera), IInputListener(inputManager), _window(window)
{
    _actionMovementMap[InputAction::MoveForward]  = glm::vec3{ 1.0f, 0.0f, 0.0f};
    _actionMovementMap[InputAction::MoveBackward] = glm::vec3{-1.0f, 0.0f, 0.0f};
    _actionMovementMap[InputAction::MoveLeft]     = glm::vec3{ 0.0f,-1.0f, 0.0f};
    _actionMovementMap[InputAction::MoveRight]    = glm::vec3{ 0.0f, 1.0f, 0.0f};
    _actionMovementMap[InputAction::MoveUp]       = glm::vec3{ 0.0f, 0.0f, 1.0f};
    _actionMovementMap[InputAction::MoveDown]     = glm::vec3{ 0.0f, 0.0f,-1.0f};
}

void CameraFreeFly::update(const float deltaTime) {

    static constexpr float speedIncrease = 3.0f;
    static constexpr float speedDecrease = 0.2f;

    static constexpr float cameraSmoothing = 6.0f;

    static constexpr float rollSpeed = 50.0f;

    glm::vec3 velocity{0.0f};

    // Movement
    for (const auto& [input, movement] : _actionMovementMap) {
        if (_inputManager.isHeld(input)) {
            velocity += movement;
        }
    }

    if (glm::length(velocity) > 0.0f) {
        velocity = glm::normalize(velocity);
    }

    float speed = _camera.getSpeed();

    if (_inputManager.isHeld(InputAction::IncreaseSpeed)) {
        speed *= speedIncrease;
    }

    if (_inputManager.isMouseLeftButtonPressed()) {
        speed *= speedDecrease;
    }

    velocity *= speed;

    const glm::vec3 currentVelocity  = _camera.getVelocity();
    const glm::vec3 smoothedVelocity = glm::mix(currentVelocity, velocity, 1.0f - expf(-cameraSmoothing * deltaTime));

    _camera.setVelocity(smoothedVelocity);

    // Rotation
    if (_dragging) {
        const float sensitivity = _camera.getRotationSensitivity();

        const glm::vec2 delta = _inputManager.getMouseDelta();

        _camera.addYaw  (-delta.x * sensitivity);
        _camera.addPitch(-delta.y * sensitivity);
        _camera.updateRotationBasis();
    }

    if (_inputManager.isHeld(InputAction::RollClockwise)) {
        _camera.addRoll(rollSpeed * deltaTime);
        _camera.updateRotationBasis();
    }

    if (_inputManager.isHeld(InputAction::RollAntiClockwise)) {
        _camera.addRoll(-rollSpeed * deltaTime);
        _camera.updateRotationBasis();
    }

    // Update camera data
    _camera.update(deltaTime);
}

void CameraFreeFly::onKeyEvent(const int key, const int action) {
}

void CameraFreeFly::onMouseClick(int button, int action) {
    _dragging = _inputManager.isMouseRightButtonPressed();

    const int cursorMode = _dragging ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL;

    glfwSetInputMode(_window, GLFW_CURSOR, cursorMode);
}

void CameraFreeFly::onMouseMove(double x, double y) {
}

void CameraFreeFly::onMouseScroll(const double, const double offsetY) {
    _camera.addFOV(static_cast<float>(offsetY));
}

} // namespace Noble
