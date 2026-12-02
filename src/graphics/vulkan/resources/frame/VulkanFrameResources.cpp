#include "VulkanFrameResources.h"

Expected<void> VulkanFrameResources::create(
    const VulkanDevice&         device,
    VulkanUniformBufferManager& uniformBufferManager,
    const std::uint32_t         framesInFlight
) noexcept {
    _device         = &device;
    _framesInFlight = framesInFlight;

    // Descriptors creation
    TRY(_descriptorManager.create(device.getLogicalDevice(), getDescriptorScheme(), framesInFlight, 1));

    TRY_ASSIGN(_frameUBO, uniformBufferManager.allocateBuffer(sizeof(FrameUniforms)));

    TRY_ASSIGN(_frameUBODescriptors, _descriptorManager.allocate());

    _frameUBODescriptors->updatePerFrameUBODescriptorSets(*_frameUBO, 0);

    return {};
}

void VulkanFrameResources::destroy() noexcept {
    _descriptorManager.destroy();

    _frameUBO->destroy();

    _device = nullptr;
}

void VulkanFrameResources::update(
    const std::uint32_t frameIndex, const std::uint32_t imageIndex, const FrameUniforms& uniforms
) {
    _frameUBO->updateMemory(frameIndex, uniforms);

    _frameIndex = frameIndex;
    _imageIndex = imageIndex;
}
