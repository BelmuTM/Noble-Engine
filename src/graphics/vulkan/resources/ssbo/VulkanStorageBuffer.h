#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"

#include "graphics/vulkan/resources/buffers/VulkanBuffer.h"

namespace Noble {

class VulkanStorageBuffer {
public:
    VulkanStorageBuffer()  = default;
    ~VulkanStorageBuffer() = default;

    VulkanStorageBuffer(const VulkanStorageBuffer&)            = delete;
    VulkanStorageBuffer& operator=(const VulkanStorageBuffer&) = delete;

    VulkanStorageBuffer(VulkanStorageBuffer&&)            = delete;
    VulkanStorageBuffer& operator=(VulkanStorageBuffer&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&  device,
        std::uint32_t        framesInFlight,
        vk::DeviceSize       size,
        vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eStorageBuffer
    ) noexcept;

    void destroy() noexcept;

    void updateMemory(
        const std::uint32_t  frameIndex,
        const void*          data,
        const vk::DeviceSize size,
        const vk::DeviceSize offset = 0
    ) const {
        _storageBuffers[frameIndex].updateMemory(data, size, offset);
    }

    template<typename StorageBufferType>
    void updateMemory(
        const std::uint32_t      frameIndex,
        const StorageBufferType& data,
        const vk::DeviceSize     offset = 0
    ) const {
        _storageBuffers[frameIndex].updateMemory(data, offset);
    }

    template<typename StorageBufferContainerType>
    requires requires(const StorageBufferContainerType& container) {
        container.data();
        container.size();
    }
    void updateArrayMemory(
        const std::uint32_t               frameIndex,
        const StorageBufferContainerType& container,
        const std::uint32_t               offset = 0
    ) const {
        _storageBuffers[frameIndex].updateArrayMemory(container.data(), container.size(), offset);
    }

    [[nodiscard]] vk::DeviceSize getBufferSize() const noexcept {
        return VulkanBuffer::align(
            _bufferSize,
            _device->getLimits().minStorageBufferOffsetAlignment
        );
    }

    [[nodiscard]]       std::vector<VulkanBuffer>& getBuffers()       noexcept { return _storageBuffers; }
    [[nodiscard]] const std::vector<VulkanBuffer>& getBuffers() const noexcept { return _storageBuffers; }

    [[nodiscard]] const VulkanBuffer& getBuffer(const std::uint32_t frameIndex) const noexcept {
        return _storageBuffers[frameIndex];
    }

protected:
    Expected<void> createStorageBuffers(vk::BufferUsageFlags usage);

    const VulkanDevice* _device = nullptr;

    std::uint32_t _framesInFlight = 0;

    vk::DeviceSize _bufferSize = 0;

    std::vector<VulkanBuffer> _storageBuffers{};
};

} // namespace Noble
