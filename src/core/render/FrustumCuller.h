#pragma once

#include "core/assets/models/Mesh.h"

#include <array>

namespace Noble {

class FrustumCuller {
public:
    FrustumCuller()  = default;
    ~FrustumCuller() = default;

    [[nodiscard]] static std::array<Math::Plane, 6> getFrustumPlanes(const glm::mat4& viewProjectionMatrix);

    [[nodiscard]] static bool testVisibility(const Math::OBB& obb, const std::array<Math::Plane, 6>& frustumPlanes);
};

} // namespace Noble
