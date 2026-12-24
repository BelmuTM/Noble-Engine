#pragma once

#include "core/scene/camera/Camera.h"

#include <glm/glm.hpp>

namespace Noble {

struct alignas(16) CameraUniforms {
    glm::mat4 viewMatrix;
    glm::mat4 viewInverseMatrix;

    glm::mat4 projectionMatrix;
    glm::mat4 projectionInverseMatrix;

    glm::vec3 cameraPosition;

    float nearPlane;
    float farPlane;

    void update(const Camera& camera) {

        viewMatrix        = camera.getViewMatrix();
        viewInverseMatrix = camera.getViewInverseMatrix();

        projectionMatrix        = camera.getProjectionMatrix();
        projectionInverseMatrix = camera.getProjectionInverseMatrix();

        // Vulkan NDC projection matrix flip
        // TODO: Move this to Vulkan RHI code
        projectionMatrix[1][1] *= -1;

        cameraPosition = camera.getPosition();

        nearPlane = camera.getNearPlane();
        farPlane  = camera.getFarPlane();
    }
};

} // namespace Noble
