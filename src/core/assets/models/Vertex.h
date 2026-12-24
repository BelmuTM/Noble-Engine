#pragma once

#include "common/HashUtils.h"

#include <glm/glm.hpp>

namespace Noble {

struct alignas(16) Vertex {
    glm::vec3 position      = {0.0f, 0.0f, 0.0f};
    glm::vec3 normal        = {0.0f, 0.0f, 0.0f};
    glm::vec4 tangent       = {0.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 color         = {1.0f, 1.0f, 1.0f};
    glm::vec2 textureCoords = {0.0f, 0.0f};

    bool operator==(const Vertex& other) const = default;
};

} // namespace Noble

template<>
struct std::hash<Noble::Vertex> {
    std::size_t operator()(Noble::Vertex const& v) const noexcept {
        std::size_t hash = 0;

        Noble::HashUtils::combine(hash, v.position);
        Noble::HashUtils::combine(hash, v.normal);
        Noble::HashUtils::combine(hash, v.tangent);
        Noble::HashUtils::combine(hash, v.color);
        Noble::HashUtils::combine(hash, v.textureCoords);

        return hash;
    }
};
