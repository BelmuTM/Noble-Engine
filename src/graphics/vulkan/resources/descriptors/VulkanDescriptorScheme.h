#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

#include <vector>

namespace Noble {

struct VulkanDescriptorBindingInfo {
    std::uint32_t              binding;
    vk::DescriptorType         type;
    vk::ShaderStageFlags       stageFlags{};
    std::uint32_t              count = 1;
    vk::DescriptorBindingFlags bindingFlags{};
};

using VulkanDescriptorScheme = std::vector<VulkanDescriptorBindingInfo>;

} // namespace Noble
