#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"

#include "graphics/vulkan/resources/buffers/VulkanBuffer.h"

namespace Noble {

class VulkanUniformBuffer {
public:
    VulkanUniformBuffer()  = default;
    ~VulkanUniformBuffer() = default;

    VulkanUniformBuffer(const VulkanUniformBuffer&)            = delete;
    VulkanUniformBuffer& operator=(const VulkanUniformBuffer&) = delete;

    VulkanUniformBuffer(VulkanUniformBuffer&&)            = delete;
    VulkanUniformBuffer& operator=(VulkanUniformBuffer&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&  device,
        std::uint32_t        framesInFlight,
        vk::DeviceSize       size,
        vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eUniformBuffer
    ) noexcept;

    void destroy() noexcept;

    void updateMemory(
        const std::uint32_t  frameIndex,
        const void*          data,
        const vk::DeviceSize size,
        const vk::DeviceSize offset = 0
    ) const {
        _uniformBuffers[frameIndex].updateMemory(data, size, offset);
    }

    template<typename UniformBufferType>
    void updateMemory(
        const std::uint32_t      frameIndex,
        const UniformBufferType& data,
        const vk::DeviceSize     offset = 0
    ) const {
        _uniformBuffers[frameIndex].updateMemory(data, offset);
    }

    template<typename UniformBufferContainerType>
    requires requires(const UniformBufferContainerType& container) {
        container.data();
        container.size();
    }
    void updateArrayMemory(
        const std::uint32_t               frameIndex,
        const UniformBufferContainerType& container,
        const std::uint32_t               offset = 0
    ) const {
        _uniformBuffers[frameIndex].updateArrayMemory(container.data(), container.size(), offset);
    }

    [[nodiscard]] vk::DeviceSize getBufferSize() const noexcept {
        return VulkanBuffer::align(
            _bufferSize,
            _device->getLimits().minUniformBufferOffsetAlignment
        );
    }

    [[nodiscard]]       std::vector<VulkanBuffer>& getBuffers()       noexcept { return _uniformBuffers; }
    [[nodiscard]] const std::vector<VulkanBuffer>& getBuffers() const noexcept { return _uniformBuffers; }

    [[nodiscard]] const VulkanBuffer& getBuffer(const std::uint32_t frameIndex) const noexcept {
        return _uniformBuffers[frameIndex];
    }

protected:
    Expected<void> createUniformBuffers(vk::BufferUsageFlags usage);

    const VulkanDevice* _device = nullptr;

    std::uint32_t _framesInFlight = 0;

    vk::DeviceSize _bufferSize = 0;

    std::vector<VulkanBuffer> _uniformBuffers{};
};

} // namespace Noble
