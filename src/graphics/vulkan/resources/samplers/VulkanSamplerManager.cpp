#include "VulkanSamplerManager.h"

namespace Noble {

Expected<void> VulkanSamplerManager::create(const VulkanDevice& device) noexcept {
    _device          = device.getLogicalDevice();
    _maxSamplerCount = device.getLimits().maxSamplerAllocationCount;
    _maxAnisotropy   = device.getLimits().maxSamplerAnisotropy;

    return {};
}

void VulkanSamplerManager::destroy() noexcept {

    for (const auto& [info, sampler] : _entries) {
        _device.destroySampler(sampler);
    }

    _entries.clear();

    _device = VK_NULL_HANDLE;
}

Expected<VulkanSamplerId> VulkanSamplerManager::getOrCreate(const VulkanSamplerInfo& info) {

    for (VulkanSamplerId id = 0; id < _entries.size(); id++) {
        if (_entries[id].info == info) return Expected(id);
    }

    if (_entries.size() + 1 >= _maxSamplerCount) {
        return VK_FAIL("Failed to create sampler: reached max allocations count (" + std::to_string(_maxSamplerCount) + ").");
    }

    vk::Sampler sampler{};
    NB_TRY_ASSIGN(sampler, createSampler(info));

    _entries.push_back({.info = info, .sampler = sampler});

    return Expected(static_cast<VulkanSamplerId>(_entries.size() - 1));
}

Expected<vk::Sampler> VulkanSamplerManager::createSampler(const VulkanSamplerInfo& info) const {

    vk::SamplerCreateInfo samplerInfo{};
    samplerInfo
        .setMagFilter(info.magFilter)
        .setMinFilter(info.minFilter)
        .setMipmapMode(info.mipmapMode)
        .setAddressModeU(info.addressU)
        .setAddressModeV(info.addressV)
        .setAddressModeW(info.addressW)
        .setMipLodBias(0.0f)
        .setAnisotropyEnable(info.anisotropy)
        .setMaxAnisotropy(info.anisotropy ? _maxAnisotropy : 1.0f)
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

}
