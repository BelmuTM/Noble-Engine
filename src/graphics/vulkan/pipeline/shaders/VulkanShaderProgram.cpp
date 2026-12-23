#include "VulkanShaderProgram.h"

#include "core/debug/Logger.h"
#include "core/debug/ScopeGuard.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanTranslate.h"

#include <spirv-reflect/spirv_reflect.h>

#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace Noble {

void VulkanShaderProgram::destroy() noexcept {

    clearShaderModules();

    _device = VK_NULL_HANDLE;
}

void VulkanShaderProgram::clearShaderModules() {

    if (_device) {
        for (const auto& module : _shaderModules) {
            _device.destroyShaderModule(module);
        }
    }

    _shaderModules.clear();
    _shaderStages.clear();
    _pushConstants.clear();
}

Expected<vk::ShaderModule> VulkanShaderProgram::createShaderModule(const std::vector<std::uint32_t>& bytecode) const {

    vk::ShaderModuleCreateInfo shaderModuleInfo{};
    shaderModuleInfo
        .setCodeSize(sizeof(std::uint32_t) * bytecode.size())
        .setPCode(bytecode.data());

    vk::ShaderModule shaderModule;
    VK_CREATE(shaderModule, _device.createShaderModule(shaderModuleInfo));

    return Expected(shaderModule);
}

Expected<void> VulkanShaderProgram::load(const ShaderBinary& binary, const vk::Device& device) {

    _binary = binary;
    _device = device;

    _shaderStages.clear();
    _pushConstants.clear();

    ScopeGuard guard{[this] { clearShaderModules(); }};

    for (const auto& entryPoint : _binary) {

        const vk::ShaderStageFlagBits stageFlags = VulkanTranslate::toVkShaderStageFlagBits(entryPoint.stage);

        vk::ShaderModule module;
        NB_TRY_ASSIGN(module, createShaderModule(entryPoint.bytecode));

        _shaderModules.push_back(module);

        vk::PipelineShaderStageCreateInfo stageInfo{};
        stageInfo
            .setStage(stageFlags)
            .setModule(module)
            .setPName(entryPoint.name.c_str());

        _shaderStages.push_back(stageInfo);

        NB_TRY(reflectShaderResources(entryPoint.name, stageFlags, entryPoint.bytecode));
    }

    guard.release();

    return {};
}

Expected<void> VulkanShaderProgram::reflectShaderResources(
    const std::string_view            entryPointName,
    const vk::ShaderStageFlags        stageFlags,
    const std::vector<std::uint32_t>& bytecode
) {

    const void*       bytecodeData = bytecode.data();
    const std::size_t bytecodeSize = bytecode.size() * sizeof(std::uint32_t);

    SpvReflectShaderModule module;
    SpvReflectResult result = spvReflectCreateShaderModule(bytecodeSize, bytecodeData, &module);

    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        return VK_FAIL("Failed to reflect SPIR-V shaders: invalid shader bytecode.");
    }

    ScopeGuard guard{[&module] { spvReflectDestroyShaderModule(&module); }};

    // Push constants

    std::uint32_t pushConstantCount = 0;
    result = spvReflectEnumeratePushConstantBlocks(&module, &pushConstantCount, nullptr);
    assert(result == SPV_REFLECT_RESULT_SUCCESS);

    std::vector<SpvReflectBlockVariable*> pushConstants(pushConstantCount);
    result = spvReflectEnumeratePushConstantBlocks(&module, &pushConstantCount, pushConstants.data());
    assert(result == SPV_REFLECT_RESULT_SUCCESS);

    for (const auto& pushConstant : pushConstants) {

        const std::string& name = pushConstant->name;

        auto [it, inserted] = _pushConstants.try_emplace(name,
            VulkanPushConstantRange{
                .stageFlags = stageFlags,
                .offset     = pushConstant->offset,
                .size       = pushConstant->size
            }
        );

        if (!inserted) {
            it->second.stageFlags |= stageFlags;
        }
    }

    // Local size (compute)

    const SpvReflectEntryPoint* entryPoint = spvReflectGetEntryPoint(&module, entryPointName.data());

    const auto [x, y, z]  = entryPoint->local_size;

    _localSize = Extent3D(x, y, z);

    Logger::info("local_size = {}, {}, {}", x, y, z);

    // Cleanup

    spvReflectDestroyShaderModule(&module);

    guard.release();

    return {};
}

}
