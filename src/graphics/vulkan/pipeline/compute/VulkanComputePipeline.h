#pragma once

#include "core/debug/ErrorHandling.h"
#include "core/render/types/Extent.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/VulkanPipeline.h"

#include <string>

namespace Noble {

struct VulkanComputePipelineDefinition {
    std::string name = "Undefined_Compute_Pipeline";

    std::string programPath;

    bool operator==(const VulkanComputePipelineDefinition&) const = default;
};

struct VulkanComputePipelineInfo {
    vk::PipelineShaderStageCreateInfo shaderStageInfo;
    VulkanPipelineLayoutInfo          layout{};
    Extent3D                          localSize{};
};

class VulkanComputePipeline final : public VulkanPipeline {
public:
    VulkanComputePipeline() = default;

    VulkanComputePipeline(const VulkanComputePipeline&)            = delete;
    VulkanComputePipeline& operator=(const VulkanComputePipeline&) = delete;

    VulkanComputePipeline(VulkanComputePipeline&&)            = delete;
    VulkanComputePipeline& operator=(VulkanComputePipeline&&) = delete;

    [[nodiscard]] Expected<void> create(
        const vk::Device& device, const VulkanComputePipelineInfo& info
    ) noexcept;

    [[nodiscard]] vk::PipelineBindPoint getBindPoint() const noexcept override {
        return vk::PipelineBindPoint::eCompute;
    }

    [[nodiscard]] Extent3D getLocalSize() const noexcept { return _localSize; }

private:
    [[nodiscard]] Expected<void> createComputePipeline(
        const vk::Device& device, const VulkanComputePipelineInfo& info
    );

    Extent3D _localSize{};
};

} // namespace Noble
