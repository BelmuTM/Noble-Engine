#pragma once

#include "core/render/BindingSlots.h"

#include "graphics/vulkan/common/VulkanHeader.h"

namespace Noble {

class VulkanPipelineManager;
class VulkanGraphResourceManager;
class VulkanDrawBatchBuilder;

struct VulkanFrameContext {
    vk::Extent2D extent{};

    std::array<vk::DescriptorSet, BindingSlots::MaterialData> globalSets{};

    vk::Buffer vertexBuffer{};
    vk::Buffer indexBuffer{};

    vk::Buffer commandsBuffer{};

    vk::QueryPool queryPool{};

    const vk::detail::DispatchLoaderDynamic* dispatchLoader = nullptr;

    const VulkanPipelineManager*      pipelineManager     = nullptr;
    const VulkanGraphResourceManager* graphResourceManager = nullptr;
    const VulkanDrawBatchBuilder*     drawBatchBuilder     = nullptr;
};

} // namespace Noble
