#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/render/types/Format.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/VulkanPipeline.h"
#include "graphics/vulkan/pipeline/graphics/VulkanGraphicsPipelineState.h"

#include <string>
#include <vector>

namespace Noble {

struct VulkanRenderTargetInfo {
    std::vector<Format> colorAttachmentFormats{};
    Format              depthAttachmentFormat = Format::Undefined;

    bool operator==(const VulkanRenderTargetInfo&) const = default;
};

struct VulkanGraphicsPipelineDefinition {
    std::string name = "Undefined_Graphics_Pipeline";

    std::string programPath;

    VulkanGraphicsPipelineState state{};
    VulkanRenderTargetInfo      target{};

    bool operator==(const VulkanGraphicsPipelineDefinition&) const = default;
};

struct VulkanGraphicsPipelineInfo {
    std::vector<vk::PipelineShaderStageCreateInfo> shaderStageInfos{};

    VulkanGraphicsPipelineState state{};
    VulkanPipelineLayoutInfo    layout{};
    VulkanRenderTargetInfo      target{};
};

class VulkanGraphicsPipeline final : public VulkanPipeline {
public:
    VulkanGraphicsPipeline() = default;

    VulkanGraphicsPipeline(const VulkanGraphicsPipeline&)            = delete;
    VulkanGraphicsPipeline& operator=(const VulkanGraphicsPipeline&) = delete;

    VulkanGraphicsPipeline(VulkanGraphicsPipeline&&)            = delete;
    VulkanGraphicsPipeline& operator=(VulkanGraphicsPipeline&&) = delete;

    [[nodiscard]] Expected<void> create(
        const vk::Device& device, const VulkanGraphicsPipelineInfo& info
    ) noexcept;

    [[nodiscard]] vk::PipelineBindPoint getBindPoint() const noexcept override {
        return vk::PipelineBindPoint::eGraphics;
    }

private:
    [[nodiscard]] Expected<void> createGraphicsPipeline(
        const vk::Device& device, const VulkanGraphicsPipelineInfo& info
    );
};

} // namespace Noble
