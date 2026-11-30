#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/compute/VulkanComputePipeline.h"
#include "graphics/vulkan/pipeline/graphics/VulkanGraphicsPipeline.h"

#include "graphics/vulkan/pipeline/shaders/VulkanShaderProgram.h"
#include "graphics/vulkan/pipeline/shaders/VulkanShaderProgramManager.h"

#include <memory>
#include <variant>
#include <vector>

class VulkanPipelineManager {
public:
    using PassBindingMap = std::unordered_map<std::string, std::uint32_t>;

    using PipelineDefinition = std::variant<VulkanGraphicsPipelineDefinition, VulkanComputePipelineDefinition>;

    VulkanPipelineManager()  = default;
    ~VulkanPipelineManager() = default;

    VulkanPipelineManager(const VulkanPipelineManager&)            = delete;
    VulkanPipelineManager& operator=(const VulkanPipelineManager&) = delete;

    VulkanPipelineManager(VulkanPipelineManager&&)            = delete;
    VulkanPipelineManager& operator=(VulkanPipelineManager&&) = delete;

    [[nodiscard]] Expected<void> create(const vk::Device& device) noexcept;

    void destroy() noexcept;

    [[nodiscard]] VulkanPipelineId registerPipeline(const PipelineDefinition& definition) {
        _definitions.push_back(definition);
        _shaderPrograms.push_back(nullptr);
        return static_cast<VulkanPipelineId>(_definitions.size() - 1);
    }

    [[nodiscard]] Expected<void> loadShaderPrograms(VulkanShaderProgramManager& shaderProgramManager);

    [[nodiscard]]  Expected<PassBindingMap> buildPassBindingMap() const;

    [[nodiscard]] Expected<void> createPipelines(std::span<const vk::DescriptorSetLayout> setLayouts);

    [[nodiscard]] const PipelineDefinition& getPipelineDefinition(const VulkanPipelineId id) const noexcept {
        return _definitions[id];
    }

    [[nodiscard]] const VulkanShaderProgram& getProgram(const VulkanPipelineId id) const noexcept {
        assert(_shaderPrograms[id] && "loadPrograms() was not called");
        return *_shaderPrograms[id];
    }

    [[nodiscard]] const VulkanPipeline* getPipeline(const VulkanPipelineId id) const {
        return id < _pipelines.size() ? _pipelines[id].get() : nullptr;
    }

private:
    vk::Device _device{};

    std::vector<PipelineDefinition> _definitions{};

    std::vector<const VulkanShaderProgram*> _shaderPrograms{};

    std::vector<std::unique_ptr<VulkanPipeline>> _pipelines{};
};
