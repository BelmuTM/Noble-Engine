#pragma once

#include "ICameraBehavior.h"

#include "core/input/InputManager.h"

namespace Noble {

class CameraFreeFly final : public ICameraBehavior {
public:
    explicit CameraFreeFly(Camera& camera, InputManager& inputManager)
        : ICameraBehavior(camera), _inputManager(inputManager) {}

    void update(float deltaTime) override;

    [[nodiscard]] bool requestCursorCapture() const noexcept override;

private:
    InputManager& _inputManager;

    bool _dragging = false;
};

} // namespace Noble
