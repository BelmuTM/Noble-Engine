#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

namespace Noble {

struct VulkanImageState {
    vk::ImageLayout         layout = vk::ImageLayout::eUndefined;
    vk::PipelineStageFlags2 stages = vk::PipelineStageFlagBits2::eAllCommands;
    vk::AccessFlags2        access = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;

    [[nodiscard]] static constexpr bool isWriteAccess(const vk::AccessFlags2 access) noexcept {
        using Access = vk::AccessFlagBits2;

        constexpr vk::AccessFlags2 imageWriteMask =
              Access::eColorAttachmentWrite
            | Access::eDepthStencilAttachmentWrite
            | Access::eShaderStorageWrite
            | Access::eShaderWrite
            | Access::eTransferWrite
            | Access::eHostWrite
            | Access::eMemoryWrite;

        return static_cast<bool>(access & imageWriteMask);
    }

    [[nodiscard]] bool needsBarrierTo(const VulkanImageState& nextState) const noexcept {
        return layout != nextState.layout
            || isWriteAccess(access)
            || isWriteAccess(nextState.access)
            || (nextState.stages & ~stages)
            || (nextState.access & ~access);
    }
};

namespace VulkanImageStates {
    inline constexpr VulkanImageState Undefined = {
        .layout = vk::ImageLayout::eUndefined,
        .stages = vk::PipelineStageFlagBits2::eTopOfPipe,
        .access = {}
    };

    inline constexpr VulkanImageState TransferDst = {
        .layout = vk::ImageLayout::eTransferDstOptimal,
        .stages = vk::PipelineStageFlagBits2::eTransfer,
        .access = vk::AccessFlagBits2::eTransferWrite
    };

    inline constexpr VulkanImageState TransferSrc = {
        .layout = vk::ImageLayout::eTransferSrcOptimal,
        .stages = vk::PipelineStageFlagBits2::eTransfer,
        .access = vk::AccessFlagBits2::eTransferRead
    };

    [[nodiscard]] constexpr VulkanImageState ShaderRead(
        const vk::PipelineStageFlags2 stages = vk::PipelineStageFlagBits2::eFragmentShader
    ) {
        return {.layout = vk::ImageLayout::eShaderReadOnlyOptimal, .stages = stages, .access = vk::AccessFlagBits2::eShaderSampledRead};
    }
}

} // namespace Noble
