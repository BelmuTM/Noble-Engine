#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

namespace Noble {

struct VulkanGraphicsPipelineState {
    vk::PrimitiveTopology topology        = vk::PrimitiveTopology::eTriangleList;
    vk::PolygonMode       polygonMode     = vk::PolygonMode::eFill;
    vk::CullModeFlags     cullMode        = vk::CullModeFlagBits::eBack;
    float                 lineWidth       = 1.0f;
    bool                  meshVertexInput = true;
    bool                  depthWrite      = false;

    bool operator==(const VulkanGraphicsPipelineState&) const = default;
};

} // namespace Noble
