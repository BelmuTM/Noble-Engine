#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/resources/descriptors/VulkanBindlessDescriptorTable.h"

#include "graphics/vulkan/resources/images/VulkanImageManager.h"

#include "graphics/vulkan/resources/materials/VulkanMaterial.h"
#include "graphics/vulkan/resources/materials/VulkanMaterialId.h"

#include "graphics/vulkan/resources/samplers/VulkanSamplerManager.h"

#include "core/assets/AssetManager.h"

namespace Noble {

class VulkanMaterialManager {
public:
    static constexpr std::uint32_t MAX_MATERIALS = 2048;

    VulkanMaterialManager()  = default;
    ~VulkanMaterialManager() = default;

    VulkanMaterialManager(const VulkanMaterialManager&)            = delete;
    VulkanMaterialManager& operator=(const VulkanMaterialManager&) = delete;

    VulkanMaterialManager(VulkanMaterialManager&&)            = delete;
    VulkanMaterialManager& operator=(VulkanMaterialManager&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&            device,
        VulkanImageManager&            imageManager,
        VulkanSamplerManager&          samplerManager,
        VulkanBindlessDescriptorTable& descriptorTable
    ) noexcept;

    void destroy() noexcept;

    Expected<VulkanMaterialId> getOrCreateMaterial(const Material& sourceMaterial);

    [[nodiscard]] Expected<void> loadTextures(const AssetManager::TexturesMap& textures) const;

    void updateMaterials() const;

    [[nodiscard]] const VulkanMaterial* getMaterial(const VulkanMaterialId id) const noexcept {
        return _materials[id].get();
    }

    [[nodiscard]] vk::DeviceAddress getBufferAddress() const noexcept {
        return _materialBuffer.getDeviceAddress();
    }

private:
    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> getSampledDescriptorIndex(const VulkanImage* image);

    VulkanImageManager*            _imageManager    = nullptr;
    VulkanSamplerManager*          _samplerManager  = nullptr;
    VulkanBindlessDescriptorTable* _descriptorTable = nullptr;

    std::vector<std::unique_ptr<VulkanMaterial>> _materials{};

    std::vector<VulkanMaterialDataGPU> _materialData{};

    VulkanBuffer _materialBuffer{};

    VulkanSamplerId _samplerId = 0;

    std::unordered_map<const VulkanImage*, VulkanBindlessHandle> _descriptors{};
};

} // namespace Noble
