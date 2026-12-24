#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"

#include <vector>

namespace Noble {

using VulkanSamplerId = std::uint32_t;

struct VulkanSamplerInfo {
    vk::Filter             magFilter  = vk::Filter::eLinear;
    vk::Filter             minFilter  = vk::Filter::eLinear;
    vk::SamplerMipmapMode  mipmapMode = vk::SamplerMipmapMode::eLinear;
    vk::SamplerAddressMode addressU   = vk::SamplerAddressMode::eRepeat;
    vk::SamplerAddressMode addressV   = vk::SamplerAddressMode::eRepeat;
    vk::SamplerAddressMode addressW   = vk::SamplerAddressMode::eRepeat;
    bool                   anisotropy = false;

    bool operator==(const VulkanSamplerInfo&) const = default;
};

class VulkanSamplerManager {
public:
    VulkanSamplerManager()  = default;
    ~VulkanSamplerManager() = default;

    VulkanSamplerManager(const VulkanSamplerManager&)            = delete;
    VulkanSamplerManager& operator=(const VulkanSamplerManager&) = delete;

    VulkanSamplerManager(VulkanSamplerManager&&)            = delete;
    VulkanSamplerManager& operator=(VulkanSamplerManager&&) = delete;

    [[nodiscard]] Expected<void> create(const VulkanDevice& device) noexcept;

    void destroy() noexcept;

    [[nodiscard]] Expected<VulkanSamplerId> getOrCreate(const VulkanSamplerInfo& info);

    [[nodiscard]] vk::Sampler getSampler(const VulkanSamplerId id) const noexcept { return _entries[id].sampler; }

    [[nodiscard]] std::size_t getSamplersCount() const noexcept { return _entries.size(); }

private:
    struct SamplerEntry {
        VulkanSamplerInfo info;
        vk::Sampler sampler;
    };

    [[nodiscard]] Expected<vk::Sampler> createSampler(const VulkanSamplerInfo& info) const;

    vk::Device    _device{};
    std::uint32_t _maxSamplerCount = 0;
    float         _maxAnisotropy   = 1.0f;

    std::vector<SamplerEntry> _entries{};
};

} // namespace Noble
