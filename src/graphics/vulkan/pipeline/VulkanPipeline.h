#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/interface/VulkanPushConstant.h"

namespace Noble {

using VulkanPipelineId = std::uint32_t;

struct VulkanPipelineLayoutInfo {
    std::vector<vk::DescriptorSetLayout> descriptorLayouts{};
    VulkanPushConstantRangesMap          pushConstantRanges{};
};

class VulkanPipeline {
public:
    VulkanPipeline()          = default;
    virtual ~VulkanPipeline() = default;

    VulkanPipeline(const VulkanPipeline&)            = delete;
    VulkanPipeline& operator=(const VulkanPipeline&) = delete;

    VulkanPipeline(VulkanPipeline&&)            = delete;
    VulkanPipeline& operator=(VulkanPipeline&&) = delete;

    void destroy() noexcept;

    [[nodiscard]] Expected<void> createPipelineLayout(
        const vk::Device& device, const VulkanPipelineLayoutInfo& info
    );

    [[nodiscard]] vk::Pipeline handle() const noexcept { return _pipeline; }

    [[nodiscard]] const vk::PipelineLayout& getLayout() const noexcept { return _pipelineLayout; }

    [[nodiscard]] virtual vk::PipelineBindPoint getBindPoint() const noexcept = 0;

    [[nodiscard]] const VulkanPushConstantRangesMap& getPushConstantRanges() const noexcept {
        return _pushConstantRanges;
    }

protected:
    vk::Device _device{};

    vk::Pipeline       _pipeline{};
    vk::PipelineLayout _pipelineLayout{};

    VulkanPushConstantRangesMap _pushConstantRanges{};
};

} // namespace Noble
