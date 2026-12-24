#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

#include "VulkanImageState.h"

namespace Noble {

namespace VulkanImageBarrier {
    [[nodiscard]] static vk::ImageMemoryBarrier2 makeImageBarrier(
        const vk::Image                  image,
        const vk::ImageSubresourceRange& range,
        const VulkanImageState&          srcState,
        const VulkanImageState&          dstState
    ) {
        return vk::ImageMemoryBarrier2()
            .setSrcStageMask(srcState.stages)
            .setSrcAccessMask(srcState.access)
            .setDstStageMask(dstState.stages)
            .setDstAccessMask(dstState.access)
            .setOldLayout(srcState.layout)
            .setNewLayout(dstState.layout)
            .setSrcQueueFamilyIndex(vk::QueueFamilyIgnored)
            .setDstQueueFamilyIndex(vk::QueueFamilyIgnored)
            .setImage(image)
            .setSubresourceRange(range);
    }

    inline void executeImageBarriers(
        const vk::CommandBuffer commandBuffer, const std::vector<vk::ImageMemoryBarrier2>& barriers
    ) {
        vk::DependencyInfo dependencyInfo{};
        dependencyInfo.setImageMemoryBarriers(barriers);

        commandBuffer.pipelineBarrier2(dependencyInfo);
    }
};

} // namespace Noble
