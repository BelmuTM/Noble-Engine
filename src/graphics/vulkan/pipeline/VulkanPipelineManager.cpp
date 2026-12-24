#include "VulkanPipelineManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include <ranges>

namespace Noble {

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

        const char* name = std::visit(
            [](const auto& definition) -> const std::string& { return definition.name; },
            _definitions[id]
        ).c_str();

        Expected<const VulkanShaderProgram*> shaderProgram = shaderProgramManager.load(path);

        if (shaderProgram.failed()) {
            return VK_FAIL(
                "Failed to load program \"{}\" for pipeline \"{}\": {}",
                path, name, shaderProgram.failure().error.message
            );
        }

        _shaderPrograms[id] = shaderProgram.value();
    }

    return {};
}

Expected<void> VulkanPipelineManager::createPipelines(std::span<const vk::DescriptorSetLayout> setLayouts) {

    _pipelines.resize(_definitions.size());

    for (VulkanPipelineId id = 0; id < _definitions.size(); ++id) {

        const auto* graphicsDefinition = std::get_if<VulkanGraphicsPipelineDefinition>(&_definitions[id]);

        const VulkanShaderProgram& program = getProgram(id);

        if (graphicsDefinition) {

            // Graphics pipeline

            VulkanGraphicsPipelineInfo graphicsInfo{};
            graphicsInfo.shaderStageInfos            = program.getShaderStages();
            graphicsInfo.state                       = graphicsDefinition->state;
            graphicsInfo.layout.descriptorLayouts    = {setLayouts.begin(), setLayouts.end()};
            graphicsInfo.layout.pushConstantRanges   = program.getPushConstants();
            graphicsInfo.target                      = graphicsDefinition->target;

            auto pipeline = std::make_unique<VulkanGraphicsPipeline>();
            NB_TRY(pipeline->create(_device, graphicsInfo));

            _pipelines[id] = std::move(pipeline);

        } else {

            // Compute pipeline

            if (program.getShaderStages().size() > 1) {
                return VK_FAIL("Failed to create compute pipeline: shader program has more than one stage.");
            }

            VulkanComputePipelineInfo computeInfo{};
            computeInfo.shaderStageInfo           = program.getShaderStages()[0];
            computeInfo.layout.descriptorLayouts  = {setLayouts.begin(), setLayouts.end()};
            computeInfo.layout.pushConstantRanges = program.getPushConstants();
            computeInfo.localSize                 = program.getLocalSize();

            auto pipeline = std::make_unique<VulkanComputePipeline>();
            NB_TRY(pipeline->create(_device, computeInfo));

            _pipelines[id] = std::move(pipeline);
        }
    }

    return {};
}

} // namespace Noble
