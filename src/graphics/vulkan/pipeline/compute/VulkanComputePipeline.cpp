#include "VulkanComputePipeline.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

Expected<void> VulkanComputePipeline::create(
    const vk::Device& device, const VulkanComputePipelineInfo& info
) noexcept {
    _device = device;

    NB_TRY(createPipelineLayout(device, info.layout));
    NB_TRY(createComputePipeline(device, info));

    return {};
}

Expected<void> VulkanComputePipeline::createComputePipeline(
    const vk::Device& device, const VulkanComputePipelineInfo& info
) {
    vk::ComputePipelineCreateInfo pipelineInfo{};
    pipelineInfo
        .setStage(info.shaderStage)
        .setLayout(_pipelineLayout);

    VK_CREATE(_pipeline, device.createComputePipeline(nullptr, pipelineInfo));

    return {};
}

}
