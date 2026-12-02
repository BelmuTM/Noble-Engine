#include "VulkanSamplerManager.h"

Expected<void> VulkanSamplerManager::create(const VulkanDevice& device) noexcept {
    _device          = device.getLogicalDevice();
    _maxSamplerCount = device.getPhysicalDevice().getProperties().limits.maxSamplerAllocationCount;
    _maxAnisotropy   = device.getPhysicalDevice().getProperties().limits.maxSamplerAnisotropy;

    return {};
}

void VulkanSamplerManager::destroy() noexcept {

    for (const auto& [descriptor, sampler] : _entries) {
        _device.destroySampler(sampler);
    }

    _entries.clear();

    _device = VK_NULL_HANDLE;
}

Expected<VulkanSamplerId> VulkanSamplerManager::getOrCreate(const VulkanSamplerDescriptor& descriptor) {

    for (VulkanSamplerId id = 0; id < _entries.size(); id++) {
        if (_entries[id].descriptor == descriptor) return Expected(id);
    }

    if (_entries.size() + 1 >= _maxSamplerCount) {
        return VK_FAIL("Failed to create sampler: reached max allocations count (" + std::to_string(_maxSamplerCount) + ").");
    }

    vk::Sampler sampler{};
    TRY_ASSIGN(sampler, createSampler(descriptor));

    _entries.push_back({.descriptor = descriptor, .sampler = sampler});

    return Expected(static_cast<VulkanSamplerId>(_entries.size() - 1));
}

Expected<vk::Sampler> VulkanSamplerManager::createSampler(const VulkanSamplerDescriptor& descriptor) const {

    vk::SamplerCreateInfo samplerInfo{};
    samplerInfo
        .setMagFilter(descriptor.magFilter)
        .setMinFilter(descriptor.minFilter)
        .setMipmapMode(descriptor.mipmapMode)
        .setAddressModeU(descriptor.addressU)
        .setAddressModeV(descriptor.addressV)
        .setAddressModeW(descriptor.addressW)
        .setMipLodBias(0.0f)
        .setAnisotropyEnable(descriptor.anisotropy)
        .setMaxAnisotropy(descriptor.anisotropy ? _maxAnisotropy : 1.0f)
        .setCompareEnable(vk::False)
        .setCompareOp(vk::CompareOp::eAlways)
        .setMinLod(0.0f)
        .setMaxLod(vk::LodClampNone)
        .setBorderColor(vk::BorderColor::eIntOpaqueBlack)
        .setUnnormalizedCoordinates(vk::False);

    vk::Sampler sampler{};
    VK_CREATE(sampler, _device.createSampler(samplerInfo));

    return Expected(sampler);
}
