#include "VulkanDescriptorSets.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

Expected<void> VulkanDescriptorSets::allocate() {

    if (!_manager) {
        return VK_FAIL("Failed to allocate descriptor sets: descriptor manager is null.");
    }

    std::vector layouts(_manager->getFramesInFlight(), _manager->getLayout());

    vk::DescriptorSetAllocateInfo descriptorSetInfo{};
    descriptorSetInfo
        .setDescriptorPool(_manager->getPool())
        .setSetLayouts(layouts);

    _descriptorSets.clear();
    _descriptorSets.reserve(_manager->getFramesInFlight());

    return _manager->allocateSets(_descriptorSets, descriptorSetInfo);
}

void VulkanDescriptorSets::update(const std::uint32_t frameIndex, const VulkanDescriptorInfo& info) const {

    if (!_manager) return;

    vk::WriteDescriptorSet descriptorSetWrite{};
    descriptorSetWrite
        .setDstSet(_descriptorSets[frameIndex])
        .setDstBinding(info.binding)
        .setDstArrayElement(info.arrayElement)
        .setDescriptorCount(1)
        .setDescriptorType(info.type);

    if (
        info.type == vk::DescriptorType::eUniformBuffer ||
        info.type == vk::DescriptorType::eStorageBuffer
    ) {
        descriptorSetWrite.setBufferInfo(info.bufferInfo);
    }

    else if (
        info.type == vk::DescriptorType::eCombinedImageSampler ||
        info.type == vk::DescriptorType::eSampledImage         ||
        info.type == vk::DescriptorType::eSampler              ||
        info.type == vk::DescriptorType::eStorageImage
    ) {
        descriptorSetWrite.setImageInfo(info.imageInfo);
    }

    _manager->updateSets(descriptorSetWrite);
}

} // namespace Noble
