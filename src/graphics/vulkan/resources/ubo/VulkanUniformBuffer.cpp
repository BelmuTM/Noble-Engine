#include "VulkanUniformBuffer.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

Expected<void> VulkanUniformBuffer::create(
    const VulkanDevice&  device,
    const std::uint32_t  framesInFlight,
    const vk::DeviceSize size
) noexcept {
    _device         = &device;
    _framesInFlight = framesInFlight;
    _bufferSize     = size;

    TRY(createUniformBuffers());

    return {};
}

void VulkanUniformBuffer::destroy() noexcept {

    for (auto& uniformBuffer : _uniformBuffers) {
        uniformBuffer.destroy();
    }

    _uniformBuffers.clear();

    _device = nullptr;
}

Expected<void> VulkanUniformBuffer::createUniformBuffers() {

    if (!_device) {
        return VK_FAIL("Failed to create storage buffers: device is null.");
    }

    _uniformBuffers.clear();
    _uniformBuffers.reserve(_framesInFlight);

    for (std::uint32_t i = 0; i < _framesInFlight; i++) {
        VulkanBuffer uniformBuffer;

        TRY(uniformBuffer.create(
            getBufferSize(),
            vk::BufferUsageFlagBits::eUniformBuffer,
            VMA_MEMORY_USAGE_CPU_TO_GPU,
            _device
        ));

        TRY(uniformBuffer.mapMemory());

        _uniformBuffers.emplace_back(std::move(uniformBuffer));
    }

    return {};
}
