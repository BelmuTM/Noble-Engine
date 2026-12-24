#include "VulkanMaterialManager.h"

#include <ranges>

namespace Noble {

Expected<void> VulkanMaterialManager::create(
    const VulkanDevice&            device,
    VulkanImageManager&            imageManager,
    VulkanSamplerManager&          samplerManager,
    VulkanBindlessDescriptorTable& descriptorTable
) noexcept {
    _imageManager    = &imageManager;
    _samplerManager  = &samplerManager;
    _descriptorTable = &descriptorTable;

    NB_TRY(_materialBuffer.create(
        MAX_MATERIALS * sizeof(VulkanMaterialDataGPU),
        vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eShaderDeviceAddress,
        VMA_MEMORY_USAGE_CPU_TO_GPU,
        &device
    ));

    NB_TRY(_materialBuffer.mapMemory());

    // Fetch / create texture sampler
    NB_TRY_ASSIGN(_samplerId, samplerManager.getOrCreate({
        .anisotropy = true
    }));

    return {};
}

void VulkanMaterialManager::destroy() noexcept {
    _materialBuffer.destroy();
}

Expected<VulkanMaterialId> VulkanMaterialManager::getOrCreateMaterial(const Material& sourceMaterial) {

    for (VulkanMaterialId id = 0; id < _materials.size(); id++) {
        if (_materials[id]->getSourceMaterial() == sourceMaterial) return Expected(id);
    }

    auto material = std::make_unique<VulkanMaterial>();
    NB_TRY(material->create(sourceMaterial, _imageManager));

    VulkanMaterialDataGPU materialData{};

    NB_TRY_ASSIGN(materialData.albedoTexture, getSampledDescriptorIndex(material->getTexture(TextureType::Albedo)));
    NB_TRY_ASSIGN(materialData.normalTexture, getSampledDescriptorIndex(material->getTexture(TextureType::Normal)));
    NB_TRY_ASSIGN(materialData.specularTexture, getSampledDescriptorIndex(material->getTexture(TextureType::Specular)));

    materialData.samplerIndex = _samplerId;

    auto materialId = static_cast<VulkanMaterialId>(_materials.size());

    _materials.push_back(std::move(material));
    _materialData.push_back(materialData);

    return Expected(materialId);
}

Expected<void> VulkanMaterialManager::loadTextures(const AssetManager::TexturesMap& textures) const {

    std::vector<Image*> images{};

    for (const auto& texture : textures | std::views::values) {
        if (!texture) continue;
        images.push_back(texture->resource.get());
    }

    NB_TRY(_imageManager->loadImages(images));

    return {};
}

void VulkanMaterialManager::updateMaterials() const {

    for (VulkanMaterialId id = 0; id < _materialData.size(); id++) {

        // TODO: Add dirty material flag

        _materialBuffer.updateMemory(_materialData[id], id * sizeof(VulkanMaterialDataGPU));
    }
}

Expected<VulkanBindlessDescriptorIndex> VulkanMaterialManager::getSampledDescriptorIndex(const VulkanImage* image) {

    const auto cachedDescriptors = _descriptors.find(image);

    if (cachedDescriptors != _descriptors.end()) {
        return _descriptorTable->acquire(cachedDescriptors->second, VulkanBindlessDescriptorBinding::SampledImage);
    }

    const VulkanBindlessHandle bindlessHandle = _descriptorTable->createHandle();

    VulkanBindlessDescriptorIndex descriptorIndex;

    NB_TRY_ASSIGN(descriptorIndex, _descriptorTable->bind(
        bindlessHandle,
        VulkanBindlessDescriptorBinding::SampledImage,
        VulkanDescriptorInfo::makeSampledImageInfo(*image, vk::ImageLayout::eShaderReadOnlyOptimal, 0)
    ));

    _descriptors.emplace(image, bindlessHandle);

    return Expected(descriptorIndex);
}

} // namespace Noble
