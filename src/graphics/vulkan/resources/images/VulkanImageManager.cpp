#include "VulkanImageManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "graphics/vulkan/resources/buffers/VulkanBuffer.h"

#include <ranges>

namespace Noble {

Expected<void> VulkanImageManager::create(
    const VulkanDevice& device, const VulkanCommandManager& commandManager
) noexcept {
    _device = &device;

    NB_TRY(_uploader.create(device, commandManager, MAX_BATCH_SIZE));

    return {};
}

void VulkanImageManager::destroy() noexcept {

    for (const auto& image : _imageCache | std::views::values) {
        image->destroy();
    }

    _imageCache.clear();

    _uploader.destroy();

    _device = nullptr;
}

Expected<void> VulkanImageManager::loadImage(VulkanImage*& image, Image* imageData) {

    if (!imageData) {
        return VK_FAIL("Failed to upload image: image is null.");
    }

    {
        // Fast path: image already in cache
        std::lock_guard lock(_mutex);

        if (const auto cachedImage = _imageCache.find(imageData->path); cachedImage != _imageCache.end()) {
            image = cachedImage->second.get();
            return {};
        }
    }

    const auto extent = vk::Extent3D{
        static_cast<std::uint32_t>(imageData->width),
        static_cast<std::uint32_t>(imageData->height),
        static_cast<std::uint32_t>(1)
    };

    const std::uint32_t mipLevels = imageData->hasMipmaps ? getMipLevels(extent) : 1;

    // Upload image to the GPU
    VulkanImage tempImage{};

    NB_TRY(_uploader.upload(
        imageData->pixels.get(),
        imageData->byteSize,
        STAGING_BUFFER_ALIGNMENT,
        [&](
            const vk::CommandBuffer commandBuffer,
            const VulkanBuffer&     stagingBuffer,
            const vk::DeviceSize    offset
        ) -> Expected<void> {

            return tempImage.createFromBuffer(
                stagingBuffer,
                offset,
                HARDCODED_IMAGE_FORMAT,
                extent,
                mipLevels,
                commandBuffer,
                _device
            );
        }
    ));

    // Free image data memory
    imageData->pixels.reset();

    NB_TRY(_uploader.flush());

    {
        // Insert image into the cache
        std::lock_guard lock(_mutex);

        auto [cachedImage, inserted] = _imageCache.try_emplace(imageData->path, nullptr);

        if (inserted) {
            cachedImage->second = std::make_unique<VulkanImage>(std::move(tempImage));
        }

        image = cachedImage->second.get();
    }

    return {};
}

Expected<void> VulkanImageManager::loadImages(const std::vector<Image*>& images) {

    for (Image* image : images) {

        if (!image) {
            return VK_FAIL("Failed to batch image for upload: image is null.");
        }

        if (_imageCache.contains(image->path)) {
            continue;
        }

        const auto extent = vk::Extent3D{
            static_cast<std::uint32_t>(image->width),
            static_cast<std::uint32_t>(image->height),
            static_cast<std::uint32_t>(1)
        };

        const std::uint32_t mipLevels = image->hasMipmaps ? getMipLevels(extent) : 1;

        // Batch the image upload
        VulkanImage tempImage{};

        NB_TRY(_uploader.upload(
            image->pixels.get(),
            image->byteSize,
            STAGING_BUFFER_ALIGNMENT,
            [&](
                const vk::CommandBuffer commandBuffer,
                const VulkanBuffer&     stagingBuffer,
                const vk::DeviceSize    offset
            ) -> Expected<void> {

                return tempImage.createFromBuffer(
                    stagingBuffer,
                    offset,
                    HARDCODED_IMAGE_FORMAT,
                    extent,
                    mipLevels,
                    commandBuffer,
                    _device
                );
            }
        ));

        // Free image data memory
        image->pixels.reset();

        _imageCache.emplace(image->path, std::make_unique<VulkanImage>(std::move(tempImage)));
    }

    return _uploader.flush();
}

} // namespace Noble
