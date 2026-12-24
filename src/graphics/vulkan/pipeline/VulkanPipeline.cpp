#include "VulkanPipeline.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include <ranges>

namespace Noble {

void VulkanPipeline::destroy() noexcept {
    if (!_device) return;

    if (_pipeline) {
        _device.destroyPipeline(_pipeline);
        _pipeline = VK_NULL_HANDLE;
    }

    if (_pipelineLayout) {
        _device.destroyPipelineLayout(_pipelineLayout);
        _pipelineLayout = VK_NULL_HANDLE;
    }

    _device = VK_NULL_HANDLE;
}

Expected<void> VulkanPipeline::createPipelineLayout(
    const vk::Device& device, const VulkanPipelineLayoutInfo& info
) {
    std::vector<vk::PushConstantRange> pushConstantRanges{};

    for (const auto& [stageFlags, offset, size] : info.pushConstantRanges | std::views::values) {
        pushConstantRanges.emplace_back(stageFlags, offset, size);
    }

    vk::PipelineLayoutCreateInfo layoutInfo{};
    layoutInfo
        .setSetLayouts(info.descriptorLayouts)
        .setPushConstantRanges(pushConstantRanges);

    VK_CREATE(_pipelineLayout, device.createPipelineLayout(layoutInfo));

    _pushConstantRanges = info.pushConstantRanges;

    return {};
}

} // namespace Noble
