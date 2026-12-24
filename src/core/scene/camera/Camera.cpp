#include "Camera.h"

#include <glm/gtx/quaternion.hpp>

#include <cmath>

namespace Noble {

Camera::Camera() {
    _orientation = glm::quatLookAt(
        glm::normalize(_target - _position),
        _up
    );

    updateRotationBasis();
}

const glm::mat4& Camera::getViewMatrix() const noexcept {

    if (_viewMatrixDirty) {
        _viewMatrix       = glm::lookAt(_position, _position + _forward, _up);
        _viewMatrixDirty  = false;
        _viewInverseValid = false;
    }

    return _viewMatrix;
}

const glm::mat4& Camera::getViewInverseMatrix() const noexcept {

    if (!_viewInverseValid) {
        _viewInverseMatrix = glm::inverse(getViewMatrix());
        _viewInverseValid  = true;
    }

    return _viewInverseMatrix;
}

const glm::mat4& Camera::getProjectionMatrix() const noexcept {

    if (_projectionMatrixDirty) {

        const float f_stops = 1.0f / std::tan(glm::radians(_fov) * 0.5f);

        _projectionMatrix[0][0] = f_stops / _aspectRatio;
        _projectionMatrix[1][1] = f_stops;

        _projectionMatrix[2][2] = 0.0f;
        _projectionMatrix[2][3] = -1.0f;
        _projectionMatrix[3][2] = _nearPlane;

        _projectionMatrixDirty  = false;
        _projectionInverseValid = false;
    }

    return _projectionMatrix;
}

const glm::mat4& Camera::getProjectionInverseMatrix() const noexcept {

    if (!_projectionInverseValid) {
        _projectionInverseMatrix = glm::inverse(getProjectionMatrix());
        _projectionInverseValid  = true;
    }

    return _projectionInverseMatrix;
}

void Camera::update(const float deltaTime) {
    move(toWorldSpace(_velocity) * deltaTime);
}

glm::vec3 Camera::toWorldSpace(const glm::vec3 vector) const {

    static constexpr glm::vec3 worldUp = {0.0f, 0.0f, 1.0f};

    auto right = glm::vec3(_right.x, _right.y, 0.0f);

    if (glm::dot(right, right) < 1e-8f) {
        right = glm::cross(glm::normalize(glm::vec3(_forward.x, _forward.y, 0.0f)), worldUp);
    }

    right = glm::normalize(right);

    const glm::vec3 forward = glm::cross(worldUp, right);

    return vector.x * forward
         + vector.y * right
         + vector.z * worldUp;
}

void Camera::updateRotationBasis() {
    _forward = _orientation * glm::vec3(0.0f, 0.0f, -1.0f);
    _right   = _orientation * glm::vec3(1.0f, 0.0f,  0.0f);
    _up      = _orientation * glm::vec3(0.0f, 1.0f,  0.0f);

    _viewMatrixDirty = true;
}

} // namespace Noble
