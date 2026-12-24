#include "VulkanImage.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "VulkanImageBarrier.h"

namespace Noble {

void VulkanImage::destroy() noexcept {
    if (!_device) return;

    const VmaAllocator& allocator = _device->getAllocator();

    if (_imageView) {
        _device->getLogicalDevice().destroyImageView(_imageView);
        _imageView = VK_NULL_HANDLE;
    }

    if (allocator && _image) {
        vmaDestroyImage(allocator, _image, _allocation);
        _image      = VK_NULL_HANDLE;
        _allocation = VK_NULL_HANDLE;
    }
}

Expected<void> VulkanImage::transitionLayout(
    const vk::CommandBuffer commandBuffer,
    const VulkanImageState& srcState,
    const VulkanImageState& dstState,
    const std::uint32_t     mipLevels
) const {

    vk::ImageSubresourceRange subresourceRange{};
    subresourceRange
        .setAspectMask(_aspectFlags)
        .setBaseMipLevel(0)
        .setLevelCount(mipLevels)
        .setBaseArrayLayer(0)
        .setLayerCount(1);

    vk::ImageMemoryBarrier2 barrier = VulkanImageBarrier::makeImageBarrier(
        _image, subresourceRange, srcState, dstState
    );

    VulkanImageBarrier::executeImageBarriers(commandBuffer, {barrier});

    return {};
}

Expected<void> VulkanImage::transitionLayout(
    const VulkanCommandManager* commandManager,
    const VulkanImageState&     srcState,
    const VulkanImageState&     dstState,
    const std::uint32_t         mipLevels
) const {

    vk::CommandBuffer commandBuffer{};
    NB_TRY(commandManager->beginSingleTimeCommands(commandBuffer));

    NB_TRY(transitionLayout(commandBuffer, srcState, dstState, mipLevels));

    NB_TRY(commandManager->endSingleTimeCommands(commandBuffer));

    return {};
}

Expected<void> VulkanImage::createImage(
    const vk::ImageType       type,
    const vk::Format          format,
    const vk::Extent3D        extent,
    const std::uint32_t       mipLevels,
    const vk::ImageUsageFlags usageFlags,
    const VmaMemoryUsage      memoryUsage,
    const VulkanDevice*       device
) {
    const vk::FormatProperties& formatProperties = device->getPhysicalDevice().getFormatProperties(format);

    if (
        usageFlags & vk::ImageUsageFlagBits::eStorage &&
        !(formatProperties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eStorageImage)
    ) {
        return VK_FAIL("Failed to create image: format does not support storage images with optimal tiling.");
    }

    const VmaAllocator& allocator = device->getAllocator();

    vk::ImageCreateInfo imageInfo{};
    imageInfo
        .setImageType(type)
        .setFormat(format)
        .setExtent(extent)
        .setMipLevels(mipLevels)
        .setArrayLayers(1)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setTiling(vk::ImageTiling::eOptimal)
        .setUsage(usageFlags)
        .setSharingMode(vk::SharingMode::eExclusive);

    VmaAllocationCreateInfo allocationInfo{};
    allocationInfo.usage = memoryUsage;

    VK_TRY(vmaCreateImage(allocator,
        reinterpret_cast<VkImageCreateInfo*>(&imageInfo),
        &allocationInfo,
        reinterpret_cast<VkImage*>(&_image),
        &_allocation,
        nullptr
    ));

    _device     = device;
    _format     = format;
    _extent     = extent;
    _usageFlags = usageFlags;

    return {};
}

Expected<void> VulkanImage::createImageView(
    const vk::ImageViewType                   type,
    const vk::Format                          format,
    const std::optional<vk::ImageAspectFlags> aspectFlags,
    const std::uint32_t                       mipLevels,
    const VulkanDevice*                       device
) {
    const vk::Device& logicalDevice = device->getLogicalDevice();

    vk::ImageAspectFlags finalAspectFlags;

    if (!aspectFlags) {
        // No aspect flags specified, infer them from format

        const bool isDepth = isDepthFormat(format);

        finalAspectFlags = isDepth
            ? vk::ImageAspectFlagBits::eDepth
            : vk::ImageAspectFlagBits::eColor;

        if (isDepth && hasStencilComponent(format)) {
            finalAspectFlags |= vk::ImageAspectFlagBits::eStencil;
        }

    } else {
        finalAspectFlags = aspectFlags.value();
    }

    vk::ImageSubresourceRange subresourceRange{};
    subresourceRange
        .setAspectMask(finalAspectFlags)
        .setBaseMipLevel(0)
        .setLevelCount(mipLevels)
        .setBaseArrayLayer(0)
        .setLayerCount(1);

    vk::ImageViewCreateInfo imageViewInfo{};
    imageViewInfo
        .setImage(_image)
        .setViewType(type)
        .setFormat(format)
        .setSubresourceRange(subresourceRange);

    VK_CREATE(_imageView, logicalDevice.createImageView(imageViewInfo));

    _aspectFlags = finalAspectFlags;

    return {};
}

void VulkanImage::copyBufferToImage(
    const vk::CommandBuffer commandBuffer,
    const vk::Buffer&       buffer,
    const vk::DeviceSize    offset
) const {

    vk::BufferImageCopy2 copyRegion{};
    copyRegion
        .setBufferOffset(offset)
        .setBufferRowLength(0)
        .setBufferImageHeight(0)
        .setImageSubresource({vk::ImageAspectFlagBits::eColor, 0, 0, 1})
        .setImageOffset({0, 0, 0})
        .setImageExtent(_extent);

    vk::CopyBufferToImageInfo2 copyBufferToImageInfo{};
    copyBufferToImageInfo
        .setSrcBuffer(buffer)
        .setDstImage(_image)
        .setDstImageLayout(vk::ImageLayout::eTransferDstOptimal)
        .setRegions({copyRegion});

    commandBuffer.copyBufferToImage2(copyBufferToImageInfo);
}

void VulkanImage::generateMipmaps(
    const vk::CommandBuffer commandBuffer,
    const vk::Extent3D      extent,
    const std::uint32_t     mipLevels
) const {
    if (mipLevels <= 1) return;

    // Precompute mip sizes
    std::vector<vk::Extent3D> mipExtents(mipLevels);
    mipExtents[0] = extent;
    for (std::uint32_t i = 1; i < mipLevels; i++) {
        mipExtents[i].width  = std::max(1u, mipExtents[i - 1].width  / 2);
        mipExtents[i].height = std::max(1u, mipExtents[i - 1].height / 2);
        mipExtents[i].depth  = std::max(1u, mipExtents[i - 1].depth  / 2);
    }

    // Generate mips
    // Start from index 1 (full resolution level)
    for (std::uint32_t i = 1; i < mipLevels; i++) {
        // Transition level i - 1 to eTransferSrcOptimal
        // Waits for level i - 1 to be filled from previous vkCmdBlitImage
        vk::ImageSubresourceRange mipLevelRange{};
        mipLevelRange
            .setAspectMask(vk::ImageAspectFlagBits::eColor)
            .setBaseMipLevel(i - 1)
            .setLevelCount(1)
            .setBaseArrayLayer(0)
            .setLayerCount(1);

        vk::ImageMemoryBarrier2 barrierPreBlit = VulkanImageBarrier::makeImageBarrier(
            _image, mipLevelRange, VulkanImageStates::TransferDst, VulkanImageStates::TransferSrc
        );

        VulkanImageBarrier::executeImageBarriers(commandBuffer, {barrierPreBlit});

        // Specify the source/destination regions targeted by the blit operation
        vk::ArrayWrapper1D<vk::Offset3D, 2> srcOffsets, dstOffsets;
        srcOffsets[0] = vk::Offset3D(0, 0, 0);
        srcOffsets[1] = vk::Offset3D(mipExtents[i - 1].width, mipExtents[i - 1].height, mipExtents[i - 1].depth);
        dstOffsets[0] = vk::Offset3D(0, 0, 0);
        dstOffsets[1] = vk::Offset3D(mipExtents[i].width, mipExtents[i].height, mipExtents[i].depth);

        vk::ImageBlit2 blit{};
        blit
            .setSrcSubresource({vk::ImageAspectFlagBits::eColor, i - 1, 0, 1})
            .setSrcOffsets(srcOffsets)
            .setDstSubresource({vk::ImageAspectFlagBits::eColor, i, 0, 1})
            .setDstOffsets(dstOffsets);

        vk::BlitImageInfo2 blitInfo{};
        blitInfo
            .setSrcImage(_image)
            .setSrcImageLayout(vk::ImageLayout::eTransferSrcOptimal)
            .setDstImage(_image)
            .setDstImageLayout(vk::ImageLayout::eTransferDstOptimal)
            .setRegions(blit)
            .setFilter(vk::Filter::eLinear);

        commandBuffer.blitImage2(blitInfo);

        // Transition level i - 1 to eShaderReadOnlyOptimal
        // Waits for the current vkCmdBlitImage to finish
        vk::ImageMemoryBarrier2 barrierPostBlit = VulkanImageBarrier::makeImageBarrier(
            _image, mipLevelRange, VulkanImageStates::TransferSrc, VulkanImageStates::ShaderRead()
        );

        VulkanImageBarrier::executeImageBarriers(commandBuffer, {barrierPostBlit});
    }

    // Transition last mip level to eShaderReadOnlyOptimal
    // The loop didn’t handle this, since the last mip level is never blitted from
    vk::ImageSubresourceRange lastMipLevelRange{};
    lastMipLevelRange
        .setAspectMask(vk::ImageAspectFlagBits::eColor)
        .setBaseMipLevel(mipLevels - 1)
        .setLevelCount(1)
        .setBaseArrayLayer(0)
        .setLayerCount(1);

    vk::ImageMemoryBarrier2 barrierLastMipLevel = VulkanImageBarrier::makeImageBarrier(
        _image, lastMipLevelRange, VulkanImageStates::TransferDst, VulkanImageStates::ShaderRead()
    );

    VulkanImageBarrier::executeImageBarriers(commandBuffer, {barrierLastMipLevel});
}

Expected<void> VulkanImage::createFromBuffer(
    const VulkanBuffer&     buffer,
    const vk::DeviceSize    bufferOffset,
    const vk::Format        format,
    const vk::Extent3D      extent,
    const std::uint32_t     mipLevels,
    const vk::CommandBuffer commandBuffer,
    const VulkanDevice*     device
) {
    const bool hasMipmaps = mipLevels > 1;

    constexpr vk::ImageAspectFlags aspectFlags = vk::ImageAspectFlagBits::eColor;

    vk::ImageUsageFlags usageFlags = vk::ImageUsageFlagBits::eTransferDst
                                   | vk::ImageUsageFlagBits::eSampled;

    if (hasMipmaps) {
        usageFlags |= vk::ImageUsageFlagBits::eTransferSrc;
    }

    NB_TRY(createImage(
        vk::ImageType::e2D,
        format,
        extent,
        mipLevels,
        usageFlags,
        VMA_MEMORY_USAGE_GPU_ONLY,
        device
    ));

    NB_TRY(transitionLayout(
        commandBuffer,
        VulkanImageStates::Undefined,
        VulkanImageStates::TransferDst,
        mipLevels
    ));

    copyBufferToImage(commandBuffer, buffer.handle(), bufferOffset);

    // Mipmaps generation
    if (hasMipmaps) {
        generateMipmaps(commandBuffer, extent, mipLevels);

    } else {
        NB_TRY(transitionLayout(
            commandBuffer,
            VulkanImageStates::TransferDst,
            VulkanImageStates::ShaderRead(),
            mipLevels
        ));
    }

    NB_TRY(createImageView(vk::ImageViewType::e2D, format, aspectFlags, mipLevels, device));

    _device = device;

    _format = format;
    _extent = extent;

    _usageFlags  = usageFlags;
    _aspectFlags = aspectFlags;

    return {};
}

} // namespace Noble
