#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/assets/shaders/ShaderAsset.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/interface/VulkanPushConstant.h"

#include <unordered_map>
#include <vector>

namespace Noble {

class VulkanShaderProgram {
public:
    VulkanShaderProgram()  = default;
    ~VulkanShaderProgram() = default;

    VulkanShaderProgram(const VulkanShaderProgram&)            = delete;
    VulkanShaderProgram& operator=(const VulkanShaderProgram&) = delete;

    VulkanShaderProgram(VulkanShaderProgram&&)            noexcept = default;
    VulkanShaderProgram& operator=(VulkanShaderProgram&&) noexcept = default;

    [[nodiscard]] Expected<void> load(const ShaderBinary& binary, const vk::Device& device);

    void destroy() noexcept;

    [[nodiscard]] const std::vector<vk::PipelineShaderStageCreateInfo>& getStages() const noexcept {
        return _shaderStages;
    }

    [[nodiscard]] const VulkanPushConstantRangesMap& getPushConstants() const noexcept {
        return _pushConstants;
    }

private:
    void clearShaderModules();

    [[nodiscard]] Expected<vk::ShaderModule> createShaderModule(const std::vector<std::uint32_t>& bytecode) const;

    [[nodiscard]] Expected<void> reflectShaderResources(
        const std::vector<std::uint32_t>& bytecode, vk::ShaderStageFlags stage
    );

    ShaderBinary _binary{};

    vk::Device _device{};

    std::vector<vk::ShaderModule>                  _shaderModules{};
    std::vector<vk::PipelineShaderStageCreateInfo> _shaderStages{};

    VulkanPushConstantRangesMap _pushConstants{};
};

}
