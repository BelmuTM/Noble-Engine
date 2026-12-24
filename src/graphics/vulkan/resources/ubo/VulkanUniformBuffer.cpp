#include "VulkanUniformBuffer.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

Expected<void> VulkanUniformBuffer::create(
    const VulkanDevice&        device,
    const std::uint32_t        framesInFlight,
    const vk::DeviceSize       size,
    const vk::BufferUsageFlags usage
) noexcept {
    _device         = &device;
    _framesInFlight = framesInFlight;
    _bufferSize     = size;

    NB_TRY(createUniformBuffers(usage));

    return {};
}

void VulkanUniformBuffer::destroy() noexcept {

    for (auto& uniformBuffer : _uniformBuffers) {
        uniformBuffer.destroy();
    }

    _uniformBuffers.clear();

    _device = nullptr;
}

Expected<void> VulkanUniformBuffer::createUniformBuffers(const vk::BufferUsageFlags usage) {

    if (!_device) {
        return VK_FAIL("Failed to create storage buffers: device is null.");
    }

    _uniformBuffers.clear();
    _uniformBuffers.reserve(_framesInFlight);

    for (std::uint32_t i = 0; i < _framesInFlight; i++) {
        VulkanBuffer uniformBuffer;

        NB_TRY(uniformBuffer.create(
            getBufferSize(),
            usage,
            VMA_MEMORY_USAGE_CPU_TO_GPU,
            _device
        ));

        NB_TRY(uniformBuffer.mapMemory());

        _uniformBuffers.emplace_back(std::move(uniformBuffer));
    }

    return {};
}

} // namespace Noble
