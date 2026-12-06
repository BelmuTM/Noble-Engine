#include "VulkanPipelineManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include <ranges>

Expected<void> VulkanPipelineManager::create(const vk::Device& device) noexcept {
    _device = device;

    return {};
}

void VulkanPipelineManager::destroy() noexcept {

    _definitions.clear();

    for (const auto& pipeline : _pipelines) {
        if (pipeline) pipeline->destroy();
    }

    _pipelines.clear();

    _device = VK_NULL_HANDLE;
}

Expected<void> VulkanPipelineManager::loadShaderPrograms(VulkanShaderProgramManager& shaderProgramManager) {

    _shaderPrograms.resize(_definitions.size(), nullptr);

    for (VulkanPipelineId id = 0; id < _definitions.size(); id++) {

        const std::string& path = std::visit(
            [](const auto& definition) -> const std::string& { return definition.programPath; },
            _definitions[id]
        );

        Expected<const VulkanShaderProgram*> shaderProgram = shaderProgramManager.load(path);

        if (shaderProgram.failed()) {
            return VK_FAIL("Failed to load program \"" + path + "\" for pipeline " + std::to_string(id) + ".");
        }

        _shaderPrograms[id] = shaderProgram.value();
    }

    return {};
}

Expected<void> VulkanPipelineManager::createPipelines(std::span<const vk::DescriptorSetLayout> setLayouts) {

    _pipelines.resize(_definitions.size());

    for (VulkanPipelineId id = 0; id < _definitions.size(); ++id) {

        const auto* definition = std::get_if<VulkanGraphicsPipelineDefinition>(&_definitions[id]);
        if (!definition) continue;

        const VulkanShaderProgram& program = getProgram(id);

        VulkanGraphicsPipelineInfo info{};
        info.shaderStages                = program.getStages();
        info.state                       = definition->state;
        info.layout.descriptorLayouts    = {setLayouts.begin(), setLayouts.end()};
        info.layout.pushConstantRanges   = program.getPushConstants();
        info.target                      = definition->target;

        auto pipeline = std::make_unique<VulkanGraphicsPipeline>();
        TRY(pipeline->create(_device, info));

        _pipelines[id] = std::move(pipeline);
    }

    return {};
}
