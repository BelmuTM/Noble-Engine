#pragma once

#include "core/scene/objects/Object.h"

namespace Noble {

class Scene {
public:
    Scene()  = default;
    ~Scene() = default;

    Scene& addObject(
        const std::string& modelPath,
        const glm::vec3    position,
        const glm::vec3    rotation,
        const glm::vec3    scale
    ) {
        _objects.emplace_back(modelPath, position, rotation, scale);
        return *this;
    }

    [[nodiscard]] const std::vector<ObjectDescriptor>& getObjects() const noexcept { return _objects; }

private:
    std::vector<ObjectDescriptor> _objects{};
};

} // namespace Noble
