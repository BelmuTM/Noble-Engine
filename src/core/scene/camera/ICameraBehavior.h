#pragma once

namespace Noble {

class Camera;

class ICameraBehavior {
public:
    explicit ICameraBehavior(Camera& camera) : _camera(camera) {}

    virtual ~ICameraBehavior() = default;

    virtual void update(float dt) = 0;

    [[nodiscard]] virtual bool requestCursorCapture() const noexcept { return false; }

protected:
    Camera& _camera;
};

} // namespace Noble
