#include "VulkanUploader.h"

Expected<void> VulkanUploader::create(
    const VulkanDevice&         device,
    const VulkanCommandManager& commandManager,
    const vk::DeviceSize        capacity
) noexcept {
    _device         = &device;
    _commandManager = &commandManager;
    _capacity       = capacity;

    // Create the staging buffer
    TRY(_stagingBuffer.create(
        capacity,
        vk::BufferUsageFlagBits::eTransferSrc,
        VMA_MEMORY_USAGE_CPU_TO_GPU,
        _device
    ));

    TRY(_stagingBuffer.mapMemory());

    return {};
}

void VulkanUploader::destroy() noexcept {

    _stagingBuffer.destroy();

    _device         = nullptr;
    _commandManager = nullptr;

    _offset = 0;
}

Expected<void> VulkanUploader::upload(
    const void*           data,
    const vk::DeviceSize  size,
    const vk::DeviceSize  alignment,
    const RecordFunction& record
) {
    if (!_device) {
        return VK_FAIL("Failed to upload buffer data: device is null.");
    }

    if (!_commandManager) {
        return VK_FAIL("Failed to upload buffer data: command manager is null.");
    }

    // Single upload if size exceeds the capacity
    if (size > _capacity) {
        return uploadDedicated(data, size, record);
    }

    vk::DeviceSize offset = VulkanBuffer::align(_offset, alignment);

    // Flush once capacity is reached
    if (offset > _capacity || size > _capacity - offset) {
        TRY(flush());
        offset = 0;
    }

    if (_commandBuffer == vk::CommandBuffer{}) {
        TRY(_commandManager->beginSingleTimeCommands(_commandBuffer));
    }

    _stagingBuffer.updateMemory(data, size, offset);

    TRY(record(_commandBuffer, _stagingBuffer, offset));

    _offset = offset + size;

    return {};
}

Expected<void> VulkanUploader::uploadDedicated(
    const void*           data,
    const vk::DeviceSize  size,
    const RecordFunction& record
) {
    TRY(flush());

    VulkanBuffer tempBuffer;
    TRY(tempBuffer.create(
        size,
        vk::BufferUsageFlagBits::eTransferSrc,
        VMA_MEMORY_USAGE_CPU_TO_GPU,
        _device
    ));

    ScopeGuard cleanup{[&tempBuffer] { tempBuffer.destroy(); }};

    TRY(tempBuffer.mapMemory());

    tempBuffer.updateMemory(data, size);

    if (_commandBuffer == vk::CommandBuffer{}) {
        TRY(_commandManager->beginSingleTimeCommands(_commandBuffer));
    }

    TRY(record(_commandBuffer, tempBuffer, 0));

    return flush();
}

Expected<void> VulkanUploader::uploadBuffer(
    const VulkanBuffer& dstBuffer,
    vk::DeviceSize      dstOffset,
    const void*         data,
    vk::DeviceSize      size
) {
    const auto* bytes = static_cast<const std::byte*>(data);

    while (size > 0) {
        const vk::DeviceSize chunk = std::min(size, _capacity);

        TRY(upload(bytes, chunk, 4,
            [&](
                const vk::CommandBuffer commandBuffer,
                const VulkanBuffer&     stagingBuffer,
                const vk::DeviceSize    offset
            ) -> Expected<void> {

                commandBuffer.copyBuffer(
                    stagingBuffer.handle(),
                    dstBuffer.handle(),
                    vk::BufferCopy{offset, dstOffset, size}
                );

                return {};
            }
        ));

        bytes     += chunk;
        dstOffset += chunk;
        size      -= chunk;
    }

    return {};
}

Expected<void> VulkanUploader::flush() {

    if (_commandBuffer) {
        TRY(_commandManager->endSingleTimeCommands(_commandBuffer));
        _commandBuffer = vk::CommandBuffer{};
    }

    _offset = 0;

    return {};
}
