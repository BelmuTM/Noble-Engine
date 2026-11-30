#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/VulkanPipeline.h"
#include "graphics/vulkan/pipeline/graphics/VulkanGraphicsPipelineState.h"

struct VulkanRenderTargetInfo {
    std::vector<vk::Format> colorAttachmentFormats{};
    vk::Format              depthAttachmentFormat = vk::Format::eUndefined;

    bool operator==(const VulkanRenderTargetInfo&) const = default;
};

struct VulkanGraphicsPipelineDefinition {
    std::string name = "Undefined_Graphics_Pipeline";

    std::string programPath;

    VulkanGraphicsPipelineState state{};
    VulkanRenderTargetInfo      target{};

    bool operator==(const VulkanGraphicsPipelineDefinition&) const = default;
};

struct VulkanGraphicsPipelineDescriptor {
    std::vector<vk::PipelineShaderStageCreateInfo> shaderStages{};

    VulkanGraphicsPipelineState    state{};
    VulkanPipelineLayoutDescriptor layout{};
    VulkanRenderTargetInfo         target{};
};

class VulkanGraphicsPipeline final : public VulkanPipeline {
public:
    VulkanGraphicsPipeline() = default;

    VulkanGraphicsPipeline(const VulkanGraphicsPipeline&)            = delete;
    VulkanGraphicsPipeline& operator=(const VulkanGraphicsPipeline&) = delete;

    VulkanGraphicsPipeline(VulkanGraphicsPipeline&&)            = delete;
    VulkanGraphicsPipeline& operator=(VulkanGraphicsPipeline&&) = delete;

    [[nodiscard]] Expected<void> create(
        const vk::Device& device, const VulkanGraphicsPipelineDescriptor& descriptor
    ) noexcept;

    [[nodiscard]] vk::PipelineBindPoint getBindPoint() const noexcept override {
        return vk::PipelineBindPoint::eGraphics;
    }

private:
    [[nodiscard]] Expected<void> createGraphicsPipeline(
        const vk::Device& device, const VulkanGraphicsPipelineDescriptor& descriptor
    );
};
