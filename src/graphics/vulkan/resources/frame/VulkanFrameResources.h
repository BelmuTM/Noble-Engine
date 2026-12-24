#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/render/frame/FramePacket.h"

#include "graphics/vulkan/resources/descriptors/VulkanDescriptorManager.h"
#include "graphics/vulkan/resources/descriptors/VulkanDescriptorSets.h"

namespace Noble {

class VulkanFrameResources {
public:
    VulkanFrameResources()  = default;
    ~VulkanFrameResources() = default;

    VulkanFrameResources(const VulkanFrameResources&)            = delete;
    VulkanFrameResources& operator=(const VulkanFrameResources&) = delete;

    VulkanFrameResources(VulkanFrameResources&&)            = delete;
    VulkanFrameResources& operator=(VulkanFrameResources&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice& device, std::uint32_t framesInFlight
    ) noexcept;

    void destroy() noexcept;

    void update(std::uint32_t frameIndex, std::uint32_t imageIndex, const FramePacket& frame);

    [[nodiscard]] std::uint32_t getFrameIndex() const noexcept { return _frameIndex; }
    [[nodiscard]] std::uint32_t getImageIndex() const noexcept { return _imageIndex; }

    [[nodiscard]] static VulkanDescriptorScheme getDescriptorScheme() noexcept {
        return {
            {.binding = 0, .type = vk::DescriptorType::eUniformBuffer, .stageFlags = vk::ShaderStageFlagBits::eAllGraphics | vk::ShaderStageFlagBits::eCompute},
            {.binding = 1, .type = vk::DescriptorType::eUniformBuffer, .stageFlags = vk::ShaderStageFlagBits::eAllGraphics | vk::ShaderStageFlagBits::eCompute}
        };
    }

    [[nodiscard]] const VulkanDescriptorManager& getDescriptorManager() const noexcept { return _descriptorManager; }

    [[nodiscard]] const VulkanDescriptorSets* getDescriptorSets() const noexcept { return _descriptorSets; }

private:
    const VulkanDevice* _device = nullptr;

    std::uint32_t _framesInFlight = 0;
    std::uint32_t _frameIndex     = 0;
    std::uint32_t _imageIndex     = 0;

    VulkanUniformBuffer _frameBuffer{};
    VulkanUniformBuffer _cameraBuffer{};

    VulkanDescriptorManager _descriptorManager{};
    VulkanDescriptorSets*   _descriptorSets = nullptr;
};

} // namespace Noble
