#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/assets/models/Material.h"

#include "graphics/vulkan/resources/images/VulkanImage.h"
#include "graphics/vulkan/resources/images/VulkanImageManager.h"

namespace Noble {

struct alignas(16) VulkanMaterialDataGPU {
    std::uint32_t albedoTexture   = 0;
    std::uint32_t normalTexture   = 0;
    std::uint32_t specularTexture = 0;
    std::uint32_t samplerIndex    = 0;
};

class VulkanMaterial {
public:
    using Textures = std::array<VulkanImage*, static_cast<std::size_t>(TextureType::Count)>;

    VulkanMaterial()  = default;
    ~VulkanMaterial() = default;

    Expected<void> create(const Material& sourceMaterial, VulkanImageManager* imageManager);

    [[nodiscard]] const Material& getSourceMaterial() const noexcept { return _sourceMaterial; }

    [[nodiscard]] const Textures& getTextures() const noexcept { return _textures; }

    [[nodiscard]] VulkanImage* getTexture(const TextureType type) const {
        return _textures[static_cast<std::size_t>(type)];
    }

    void setTexture(const TextureType type, VulkanImage* image) {
        _textures[static_cast<std::size_t>(type)] = image;
    }

private:
    Expected<void> loadTexture(
        VulkanImageManager* imageManager,
        TextureType         type,
        const std::string&  path,
        const glm::vec3&    fallbackColor = {1.0f, 1.0f, 1.0f}
    );

    Expected<void> loadTextures(VulkanImageManager* imageManager);

    Material _sourceMaterial{};

    Textures _textures{};
};

} // namespace Noble
