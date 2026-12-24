#include "VulkanBuffer.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

VulkanBuffer::VulkanBuffer(VulkanBuffer&& other) noexcept {
    _device        = other._device;
    _buffer        = other._buffer;
    _bufferSize    = other._bufferSize;
    _deviceAddress = other._deviceAddress;
    _allocation    = other._allocation;
    _mappedPointer = other._mappedPointer;

    other._device        = nullptr;
    other._buffer        = VK_NULL_HANDLE;
    other._bufferSize    = 0;
    other._deviceAddress = 0;
    other._allocation    = VK_NULL_HANDLE;
    other._mappedPointer = VK_NULL_HANDLE;
}

VulkanBuffer& VulkanBuffer::operator=(VulkanBuffer&& other) noexcept {
    if (this != &other) {
        destroy();

        _device        = other._device;
        _buffer        = other._buffer;
        _bufferSize    = other._bufferSize;
        _deviceAddress = other._deviceAddress;
        _allocation    = other._allocation;
        _mappedPointer = other._mappedPointer;

        other._device        = nullptr;
        other._buffer        = VK_NULL_HANDLE;
        other._bufferSize    = 0;
        other._deviceAddress = 0;
        other._allocation    = VK_NULL_HANDLE;
        other._mappedPointer = VK_NULL_HANDLE;
    }
    return *this;
}

Expected<void> VulkanBuffer::create(
    const vk::DeviceSize       size,
    const vk::BufferUsageFlags usage,
    const VmaMemoryUsage       memoryUsage,
    const VulkanDevice*        device
) noexcept {
    _device = device;

    NB_TRY(createBuffer(_buffer, _allocation, size, usage, memoryUsage, device));

    _bufferSize = size;

    // Check if the buffer can be used to get its device address
    if (usage & vk::BufferUsageFlagBits::eShaderDeviceAddress) {
        vk::BufferDeviceAddressInfo deviceAddressInfo{};
        deviceAddressInfo.setBuffer(_buffer);
        _deviceAddress = _device->getLogicalDevice().getBufferAddress(deviceAddressInfo);
    }

    return {};
}

void VulkanBuffer::destroy() noexcept {
    if (!_device) return;

    const VmaAllocator& allocator = _device->getAllocator();

    if (allocator && _buffer) {
        unmapMemory();
        vmaDestroyBuffer(allocator, _buffer, _allocation);

        _buffer     = VK_NULL_HANDLE;
        _allocation = VK_NULL_HANDLE;
    }

    _device        = nullptr;
    _mappedPointer = nullptr;
}

Expected<void> VulkanBuffer::createBuffer(
    vk::Buffer&                buffer,
    VmaAllocation&             allocation,
    const vk::DeviceSize       size,
    const vk::BufferUsageFlags usage,
    const VmaMemoryUsage       memoryUsage,
    const VulkanDevice*        device
) {
    if (size == 0) {
        return VK_FAIL("Failed to create buffer: size is 0.");
    }

    const VmaAllocator& allocator = device->getAllocator();

    vk::BufferCreateInfo bufferInfo{};
    bufferInfo
        .setSize(size)
        .setUsage(usage)
        .setSharingMode(vk::SharingMode::eExclusive);

    VmaAllocationCreateInfo allocationInfo{};
    allocationInfo.usage = memoryUsage;

    VK_TRY(vmaCreateBuffer(allocator,
         reinterpret_cast<const VkBufferCreateInfo*>(&bufferInfo),
         &allocationInfo,
         reinterpret_cast<VkBuffer*>(&buffer),
         &allocation,
         nullptr
    ));

    return {};
}

Expected<void> VulkanBuffer::copyBuffer(
    const vk::Buffer&           srcBuffer,
    const vk::Buffer&           dstBuffer,
    const vk::DeviceSize        size,
    const vk::DeviceSize        srcOffset,
    const vk::DeviceSize        dstOffset,
    const VulkanCommandManager* commandManager
) {
    vk::CommandBuffer copyCommandBuffer{};
    NB_TRY(commandManager->beginSingleTimeCommands(copyCommandBuffer));

    vk::BufferCopy2 copyRegion{srcOffset, dstOffset, size};

    vk::CopyBufferInfo2 copyBufferInfo{};
    copyBufferInfo
        .setSrcBuffer(srcBuffer)
        .setDstBuffer(dstBuffer)
        .setRegions({copyRegion});

    copyCommandBuffer.copyBuffer2(copyBufferInfo);

    NB_TRY(commandManager->endSingleTimeCommands(copyCommandBuffer));

    return {};
}

Expected<void> VulkanBuffer::copyFrom(
    const vk::Buffer&           srcBuffer,
    const VulkanCommandManager* commandManager,
    vk::DeviceSize              size,
    const vk::DeviceSize        srcOffset,
    const vk::DeviceSize        dstOffset
) const {
    if (size == VK_WHOLE_SIZE) size = _bufferSize;

    NB_TRY(copyBuffer(srcBuffer, _buffer, size, srcOffset, dstOffset, commandManager));

    return {};
}

Expected<void> VulkanBuffer::mapMemory() {
    if (!_device || !_allocation) {
        return VK_FAIL("Failed to map buffer memory: device or memory not initialized.");
    }

    VK_TRY(vmaMapMemory(_device->getAllocator(), _allocation, &_mappedPointer));

    if (!_mappedPointer) {
        return VK_FAIL("Failed to map buffer memory: mapped memory pointer is null.");
    }

    return {};
}

void VulkanBuffer::unmapMemory() {
    if (_device && _allocation && _mappedPointer) {
        const VmaAllocator& allocator = _device->getAllocator();
        vmaUnmapMemory(allocator, _allocation);
        _mappedPointer = nullptr;
    }
}

} // namespace Noble
