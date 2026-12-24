#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

namespace Noble {

struct VulkanBufferState {
    vk::PipelineStageFlags2 stages = vk::PipelineStageFlagBits2::eAllCommands;
    vk::AccessFlags2        access = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;

    [[nodiscard]] static constexpr bool isWriteAccess(const vk::AccessFlags2 access) noexcept {
        using Access = vk::AccessFlagBits2;

        constexpr vk::AccessFlags2 bufferWriteMask =
              Access::eShaderStorageWrite
            | Access::eShaderWrite
            | Access::eTransferWrite
            | Access::eHostWrite
            | Access::eMemoryWrite;

        return static_cast<bool>(access & bufferWriteMask);
    }

    [[nodiscard]] bool needsBarrierTo(const VulkanBufferState& nextState) const noexcept {
        return isWriteAccess(access)
            || isWriteAccess(nextState.access)
            || (nextState.stages & ~stages)
            || (nextState.access & ~access);
    }
};

} // namespace Noble
