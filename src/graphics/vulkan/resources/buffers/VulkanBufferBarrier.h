#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

#include "VulkanBufferState.h"

namespace Noble::VulkanBufferBarrier {

[[nodiscard]] static vk::BufferMemoryBarrier2 makeBufferBarrier(
    const vk::Buffer         buffer,
    const VulkanBufferState& srcState,
    const VulkanBufferState& dstState
) {
    return vk::BufferMemoryBarrier2()
        .setSrcStageMask(srcState.stages)
        .setSrcAccessMask(srcState.access)
        .setDstStageMask(dstState.stages)
        .setDstAccessMask(dstState.access)
        .setSrcQueueFamilyIndex(vk::QueueFamilyIgnored)
        .setDstQueueFamilyIndex(vk::QueueFamilyIgnored)
        .setBuffer(buffer)
        .setOffset(0)
        .setSize(vk::WholeSize);
}

} // namespace Noble::VulkanBufferBarrier
