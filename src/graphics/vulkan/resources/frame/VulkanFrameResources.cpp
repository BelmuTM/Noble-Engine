#include "VulkanFrameResources.h"

namespace Noble {

Expected<void> VulkanFrameResources::create(
    const VulkanDevice& device, const std::uint32_t framesInFlight
) noexcept {
    _device         = &device;
    _framesInFlight = framesInFlight;

    // Create uniform buffers
    NB_TRY(_frameBuffer.create(device, framesInFlight, sizeof(FrameUniforms)));
    NB_TRY(_cameraBuffer.create(device, framesInFlight, sizeof(CameraUniforms)));

    // Create descriptor manager
    NB_TRY(_descriptorManager.create(device.getLogicalDevice(), getDescriptorScheme(), framesInFlight, 1));

    // Allocate descriptors
    NB_TRY_ASSIGN(_descriptorSets, _descriptorManager.allocate());

    // Update descriptors
    _descriptorSets->updatePerFrame([&](const std::uint32_t frameIndex) {
        return VulkanDescriptorInfo::makeUniformBufferInfo(_frameBuffer, 0, frameIndex);
    });

    _descriptorSets->updatePerFrame([&](const std::uint32_t frameIndex) {
        return VulkanDescriptorInfo::makeUniformBufferInfo(_cameraBuffer, 1, frameIndex);
    });

    return {};
}

void VulkanFrameResources::destroy() noexcept {

    _frameBuffer.destroy();
    _cameraBuffer.destroy();

    _descriptorManager.destroy();

    _device = nullptr;
}

void VulkanFrameResources::update(
    const std::uint32_t frameIndex, const std::uint32_t imageIndex, const FramePacket& frame
) {
    _frameBuffer.updateMemory(frameIndex, frame.frameUniforms);
    _cameraBuffer.updateMemory(frameIndex, frame.cameraUniforms);

    _frameIndex = frameIndex;
    _imageIndex = imageIndex;
}

} // namespace Noble
