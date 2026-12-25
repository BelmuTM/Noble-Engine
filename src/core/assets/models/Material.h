#pragma once

#include "common/HashUtils.h"
#include "debug/Logger.h"

#include "core/assets/AssetPaths.h"

#include <glm/glm.hpp>

#include <filesystem>
#include <string>

namespace Noble {

enum class TextureType {
    Albedo,
    Normal,
    Specular,
    Count
};

struct Material {
    std::string name = "Undefined_Material";

    glm::vec3 diffuse{1.0f, 1.0f, 1.0f};
    glm::vec3 normal{0.5f, 0.5f, 1.0f};
    glm::vec3 specular{0.0f, 0.0f, 0.0f};
    glm::vec3 emission{0.0f, 0.0f, 0.0f};

    std::string albedoPath;
    std::string normalPath;
    std::string specularPath;
    std::string roughnessPath;
    std::string metallicPath;

    double ior       = 1.0;
    double metallic  = 0.0;
    double roughness = 0.0;

    bool operator==(const Material& other) const noexcept = default;
};

struct MaterialHash {
    std::size_t operator()(const Material& m) const noexcept {
        std::size_t hash = 0;

        HashUtils::combine(hash, m.name);
        HashUtils::combine(hash, m.albedoPath);
        HashUtils::combine(hash, m.normalPath);
        HashUtils::combine(hash, m.specularPath);
        HashUtils::combine(hash, m.roughnessPath);
        HashUtils::combine(hash, m.metallicPath);


        HashUtils::combine(hash, m.diffuse);
        HashUtils::combine(hash, m.specular);
        HashUtils::combine(hash, m.emission);

        HashUtils::combine(hash, m.ior);
        HashUtils::combine(hash, m.metallic);
        HashUtils::combine(hash, m.roughness);

        return hash;
    }
};

namespace TextureHelper {

    [[nodiscard]] inline std::string resolveTexturePath(const std::string& texturePath, const std::string& modelName) {

        if (texturePath.empty()) return "";

        const std::filesystem::path root = AssetPaths::TEXTURES;

        // textures/texturePath
        if (const auto path = root / texturePath; std::filesystem::exists(path)) {
            return path.string();
        }

        // textures/modelName/fileName
        const auto fileName = std::filesystem::path(texturePath).filename();

        if (const auto path = root / modelName / fileName; std::filesystem::exists(path)) {
            return path.string();
        }

        Logger::warning("Texture \"{}\" not found for model \"{}\"", texturePath, modelName);

        return "";
    }

}

} // namespace Noble
