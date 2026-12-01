#pragma once

#include "core/debug/ErrorHandling.h"

#include "VulkanUniformBuffer.h"

class VulkanUniformBufferManager {
public:
    VulkanUniformBufferManager()  = default;
    ~VulkanUniformBufferManager() = default;

    VulkanUniformBufferManager(const VulkanUniformBufferManager&)            = delete;
    VulkanUniformBufferManager& operator=(const VulkanUniformBufferManager&) = delete;

    VulkanUniformBufferManager(VulkanUniformBufferManager&&)            = delete;
    VulkanUniformBufferManager& operator=(VulkanUniformBufferManager&&) = delete;

    [[nodiscard]] Expected<void> create(const VulkanDevice& device, std::uint32_t framesInFlight) noexcept;

    void destroy() noexcept;

    [[nodiscard]] Expected<VulkanUniformBuffer*> allocateBuffer(vk::DeviceSize size);

private:
    const VulkanDevice* _device = nullptr;

    std::uint32_t _framesInFlight = 0;

    std::vector<std::unique_ptr<VulkanUniformBuffer>> _uniformBuffers{};
};
