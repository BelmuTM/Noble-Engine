#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/interface/VulkanPushConstant.h"

#include <unordered_map>
#include <vector>

class VulkanShaderProgram {
public:
    struct DescriptorBindingInfo {
        std::uint32_t      binding;
        vk::DescriptorType type;
    };

    VulkanShaderProgram()  = default;
    ~VulkanShaderProgram() = default;

    VulkanShaderProgram(const VulkanShaderProgram&)            = delete;
    VulkanShaderProgram& operator=(const VulkanShaderProgram&) = delete;

    VulkanShaderProgram(VulkanShaderProgram&&)            noexcept = default;
    VulkanShaderProgram& operator=(VulkanShaderProgram&&) noexcept = default;

    void destroy() noexcept;

    [[nodiscard]] Expected<void> loadFromFiles(const std::vector<std::string>& paths, const vk::Device& device);

    [[nodiscard]] Expected<void> load(const std::string& path, const vk::Device& device);

    [[nodiscard]] const std::vector<vk::PipelineShaderStageCreateInfo>& getStages() const noexcept {
        return _shaderStages;
    }

    [[nodiscard]] const std::unordered_map<std::string, DescriptorBindingInfo>& getDescriptorBindings() const noexcept {
        return _descriptorBindings;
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

    static std::string extractStageExtension(const std::string& path) noexcept;

    static std::vector<std::uint32_t> readShaderSPIRVBytecode(const std::string& path) noexcept;

    static std::vector<std::string> findShaderFilePaths(const std::string& path);

    vk::Device _device{};

    std::vector<vk::ShaderModule>                  _shaderModules{};
    std::vector<vk::PipelineShaderStageCreateInfo> _shaderStages{};

    std::unordered_map<std::string, DescriptorBindingInfo> _descriptorBindings{};

    VulkanPushConstantRangesMap _pushConstants{};
};
