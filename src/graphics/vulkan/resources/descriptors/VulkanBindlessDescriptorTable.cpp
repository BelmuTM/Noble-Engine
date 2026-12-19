#include "VulkanBindlessDescriptorTable.h"

namespace Noble {

Expected<void> VulkanBindlessDescriptorTable::create(const vk::Device& device) noexcept {

    NB_TRY(_descriptorManager.create(device, getDescriptorScheme(), 1, 1));

    NB_TRY_ASSIGN(_descriptorSet, _descriptorManager.allocate());

    return {};
}

void VulkanBindlessDescriptorTable::destroy() noexcept {
    _descriptorManager.destroy();

    _descriptorSet = nullptr;

    _registeredSamplers = 0;
}

Expected<VulkanBindlessDescriptorIndex> VulkanBindlessDescriptorTable::allocate(
    const VulkanBindlessDescriptorBinding binding
) {

    const auto slot = static_cast<std::size_t>(binding);

    if (_nextIndex[slot] >= CAPACITIES[slot]) {
        return VK_FAIL("Failed to allocate a bindless descriptor index: the binding is full.");
    }

    return Expected(_nextIndex[slot]++);
}

Expected<VulkanBindlessDescriptorIndex> VulkanBindlessDescriptorTable::getOrCreateSampledImage(
    const VulkanImage* image
) {
    const auto cachedSampledIndex = _sampledImageDescriptorIndices.find(image);

    if (cachedSampledIndex != _sampledImageDescriptorIndices.end()) {
        return Expected(cachedSampledIndex->second);
    }

    VulkanBindlessDescriptorIndex index;
    NB_TRY_ASSIGN(index, allocate(VulkanBindlessDescriptorBinding::SampledImage));

    updateSampledImage(index, image, vk::ImageLayout::eShaderReadOnlyOptimal);

    _sampledImageDescriptorIndices.emplace(image, index);

    return Expected(index);
}

void VulkanBindlessDescriptorTable::update(
    const VulkanBindlessDescriptorBinding binding,
    const VulkanBindlessDescriptorIndex   index,
    VulkanDescriptorInfo                  info
) const {
    const auto slot = static_cast<std::size_t>(binding);

    info.type         = TYPES[slot];
    info.binding      = static_cast<std::uint32_t>(binding);
    info.arrayElement = index;

    _descriptorSet->update(0, info);
}

void VulkanBindlessDescriptorTable::updateSampledImage(
    const VulkanBindlessDescriptorIndex index,
    const VulkanImage*                  image,
    const vk::ImageLayout               layout
) const {
    update(
        VulkanBindlessDescriptorBinding::SampledImage,
        index,
        VulkanDescriptorInfo::makeSampledImageInfo(*image, layout, BINDING_SAMPLED_IMAGES)
    );
}

void VulkanBindlessDescriptorTable::updateSampledImage(const VulkanImage* image, const vk::ImageLayout layout) const {

    const auto cachedSampledIndex = _sampledImageDescriptorIndices.find(image);
    assert(cachedSampledIndex != _sampledImageDescriptorIndices.end());

    updateSampledImage(cachedSampledIndex->second, image, layout);
}

Expected<void> VulkanBindlessDescriptorTable::syncSamplerDescriptors(const VulkanSamplerManager& samplerManager) {

    while (_registeredSamplers < samplerManager.getSamplersCount()) {

        VulkanBindlessDescriptorIndex samplerDescriptorId;
        NB_TRY_ASSIGN(samplerDescriptorId, allocate(VulkanBindlessDescriptorBinding::Sampler));

        update(
            VulkanBindlessDescriptorBinding::Sampler,
            samplerDescriptorId,
            VulkanDescriptorInfo::makeSamplerInfo(samplerManager.getSampler(_registeredSamplers), BINDING_SAMPLERS)
        );

        _registeredSamplers++;
    }

    return {};
}

}
