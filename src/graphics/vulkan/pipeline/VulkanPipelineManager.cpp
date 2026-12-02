#include "VulkanPipelineManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include <ranges>

#include "graphics/vulkan/rendergraph/nodes/VulkanPassBindings.h"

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

Expected<VulkanPipelineManager::PassBindingMap> VulkanPipelineManager::buildPassBindingMap() const {

    PassBindingMap map;

    std::unordered_map<std::uint32_t, std::string> nameOfBinding;

    for (const VulkanShaderProgram* program : _shaderPrograms) {

        for (const auto& [name, info] : program->getDescriptorBindings()) {

            const auto expected = VulkanPassDescriptorBindingsInfo::typeOf(info.binding);
            if (!expected || *expected != info.type) {
                return VK_FAIL("\"" + name + "\" is outside the pass layout or has the wrong descriptor type.");
            }

            const auto [nameIt, nameNew] = map.try_emplace(name, info.binding);
            if (!nameNew && nameIt->second != info.binding) {
                return VK_FAIL("\"" + name + "\" is declared at different bindings in different shaders.");
            }

            const auto [bindIt, bindNew] = nameOfBinding.try_emplace(info.binding, name);
            if (!bindNew && bindIt->second != name) {
                return VK_FAIL("Binding " + std::to_string(info.binding) + " has two names: \"" + bindIt->second + "\" and \"" + name + "\".");
            }
        }
    }
    
    return Expected(std::move(map));
}

Expected<void> VulkanPipelineManager::createPipelines(std::span<const vk::DescriptorSetLayout> setLayouts) {

    _pipelines.resize(_definitions.size());

    for (VulkanPipelineId id = 0; id < _definitions.size(); ++id) {

        const auto* definition = std::get_if<VulkanGraphicsPipelineDefinition>(&_definitions[id]);
        if (!definition) continue;

        const VulkanShaderProgram& program = getProgram(id);

        VulkanGraphicsPipelineDescriptor descriptor{};
        descriptor.shaderStages                = program.getStages();
        descriptor.state                       = definition->state;
        descriptor.layout.descriptorLayouts    = {setLayouts.begin(), setLayouts.end()};
        descriptor.layout.pushConstantRanges   = program.getPushConstants();
        descriptor.target                      = definition->target;

        auto pipeline = std::make_unique<VulkanGraphicsPipeline>();
        TRY(pipeline->create(_device, descriptor));

        _pipelines[id] = std::move(pipeline);
    }

    return {};
}
