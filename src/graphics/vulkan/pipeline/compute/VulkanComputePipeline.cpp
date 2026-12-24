#include "VulkanComputePipeline.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

Expected<void> VulkanComputePipeline::create(
    const vk::Device& device, const VulkanComputePipelineInfo& info
) noexcept {
    _device = device;

    NB_TRY(createPipelineLayout(device, info.layout));

    Expected<void> computePipelineResult = createComputePipeline(device, info);

    if (computePipelineResult.failed()) {
        destroy();
        return computePipelineResult;
    }

    _localSize = info.localSize;

    return {};
}

Expected<void> VulkanComputePipeline::createComputePipeline(
    const vk::Device& device, const VulkanComputePipelineInfo& info
) {

    if (info.shaderStageInfo.stage != vk::ShaderStageFlagBits::eCompute) {
        return VK_FAIL("Failed to create compute pipeline: missing compute shader stage flag.");
    }

    vk::ComputePipelineCreateInfo pipelineInfo{};
    pipelineInfo
        .setStage(info.shaderStageInfo)
        .setLayout(_pipelineLayout);

    VK_CREATE(_pipeline, device.createComputePipeline(nullptr, pipelineInfo));

    return {};
}

} // namespace Noble
