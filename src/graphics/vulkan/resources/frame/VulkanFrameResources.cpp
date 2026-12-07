#include "VulkanFrameResources.h"

Expected<void> VulkanFrameResources::create(
    const VulkanDevice& device, const std::uint32_t framesInFlight
) noexcept {
    _device         = &device;
    _framesInFlight = framesInFlight;

    // Create frame uniforms buffer
    TRY(_frameBuffer.create(device, framesInFlight, sizeof(FrameUniforms)));

    // Create descriptor manager
    TRY(_descriptorManager.create(device.getLogicalDevice(), getDescriptorScheme(), framesInFlight, 1));

    // Allocate descriptors
    TRY_ASSIGN(_descriptors, _descriptorManager.allocate());

    // Update descriptors
    _descriptors->updatePerFrameUBODescriptorSets(_frameBuffer, 0);

    return {};
}

void VulkanFrameResources::destroy() noexcept {

    _frameBuffer.destroy();

    _descriptorManager.destroy();

    _device = nullptr;
}

void VulkanFrameResources::update(
    const std::uint32_t frameIndex, const std::uint32_t imageIndex, const FrameUniforms& uniforms
) {
    _frameBuffer.updateMemory(frameIndex, uniforms);

    _frameIndex = frameIndex;
    _imageIndex = imageIndex;
}
