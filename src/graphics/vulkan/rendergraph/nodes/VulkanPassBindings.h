#pragma once

#include "graphics/vulkan/rendergraph/resources/VulkanGraphResource.h"
#include "graphics/vulkan/resources/descriptors/VulkanDescriptorManager.h"

#include <vector>

class VulkanPipeline;
class VulkanDescriptorSets;

struct VulkanPassBindings {
    const VulkanDescriptorSets* sets = nullptr;
};

struct VulkanPassBoundResource {
    VulkanGraphResourceId resourceId = 0;
    std::uint32_t         binding    = 0;
};

struct VulkanPassDescriptorBinding {
    VulkanDescriptorSets*                sets = nullptr;
    std::vector<VulkanPassBoundResource> bindings{};
};

namespace VulkanPassDescriptorBindingsInfo {
    inline constexpr std::uint32_t ImageSamplersBegin  = 0;
    inline constexpr std::uint32_t StorageImagesBegin  = 16;
    inline constexpr std::uint32_t StorageBuffersBegin = 32;
    inline constexpr std::uint32_t TotalBindings       = 48;

    [[nodiscard]] constexpr std::optional<vk::DescriptorType> typeOf(const std::uint32_t binding) {
        if (binding < StorageImagesBegin)  return vk::DescriptorType::eCombinedImageSampler;
        if (binding < StorageBuffersBegin) return vk::DescriptorType::eStorageImage;
        if (binding < TotalBindings)       return vk::DescriptorType::eStorageBuffer;
        return std::nullopt;
    }

    inline VulkanDescriptorScheme makeScheme() {
        VulkanDescriptorScheme scheme;

        for (std::uint32_t b = 0; b < TotalBindings; ++b) {
            scheme.emplace_back(b, *typeOf(b), vk::ShaderStageFlagBits::eAll, 1);
        }

        return scheme;
    }
}
