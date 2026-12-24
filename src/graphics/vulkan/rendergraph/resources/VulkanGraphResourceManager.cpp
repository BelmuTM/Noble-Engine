#include "VulkanGraphResourceManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanTranslate.h"

#include "graphics/vulkan/rendergraph/VulkanRenderGraph.h"

namespace Noble {

Expected<void> VulkanGraphResourceManager::create(
    const VulkanDevice&            device,
    VulkanBindlessDescriptorTable& descriptorTable
) noexcept {
    _device          = &device;
    _descriptorTable = &descriptorTable;

    return {};
}

void VulkanGraphResourceManager::destroy() noexcept {

    for (const auto& imageEntry : _imageEntries) {
        if (imageEntry.image) {
            imageEntry.image->destroy();
        }
    }

    _imageEntries.clear();

    for (const auto& bufferEntry : _bufferEntries) {
        if (bufferEntry.buffer) {
            bufferEntry.buffer->destroy();
        }
    }

    _bufferEntries.clear();

    _device = nullptr;
}

Expected<void> VulkanGraphResourceManager::recreate(const vk::Extent2D swapchainExtent) const {

    for (auto& imageEntry : _imageEntries) {

        auto& [resource, image, descriptors] = imageEntry;

        if (!image) continue;

        const vk::Extent3D extent =
            VulkanTranslate::toVkExtent3D(resource->info.size.resolve(VulkanTranslate::fromVkExtent2D(swapchainExtent)));

        if (extent == image->getExtent()) continue; // Fixed-size resource, or unchanged

        image->destroy();

        NB_TRY(createResourceImage(
            *image,
            image->getFormat(),
            extent,
            resource->info.mipLevels,
            resource->usageFlags,
            _device
        ));

        NB_TRY(writeDescriptors(imageEntry));
    }

    return {};
}

[[nodiscard]] GraphResourceId VulkanGraphResourceManager::registerImage(
    const GraphImageInfo& info, const std::function<VulkanImage*()>& imageResolver
) {
    const auto id = static_cast<GraphResourceId>(_imageEntries.size());

    ImageEntry imageEntry{};
    imageEntry.resource = std::make_unique<VulkanGraphImage>(info);

    // Image handle
    if (imageResolver) {

        imageEntry.resource->setImageResolver(imageResolver);

    } else {

        imageEntry.image = std::make_unique<VulkanImage>();
        imageEntry.resource->setImage(imageEntry.image.get());

    }

    // Descriptors handle
    imageEntry.descriptors = _descriptorTable->createHandle();

    _imageEntries.push_back(std::move(imageEntry));

    return id;
}

[[nodiscard]] GraphResourceId VulkanGraphResourceManager::registerBuffer(
    const GraphBufferInfo& info, const std::function<VulkanBuffer*()>& bufferResolver
) {
    const auto id = static_cast<GraphResourceId>(_bufferEntries.size());

    BufferEntry bufferEntry{};
    bufferEntry.resource = std::make_unique<VulkanGraphBuffer>(info);

    // Buffer handle
    if (bufferResolver) {

        bufferEntry.resource->setBufferResolver(bufferResolver);

    } else {

        bufferEntry.buffer = std::make_unique<VulkanBuffer>();
        bufferEntry.resource->setBuffer(bufferEntry.buffer.get());

    }

    _bufferEntries.push_back(std::move(bufferEntry));

    return id;
}

Expected<void> VulkanGraphResourceManager::createResourceImage(
    VulkanImage&              resourceImage,
    const vk::Format          format,
    const vk::Extent3D        extent,
    const std::uint32_t       mipLevels,
    const vk::ImageUsageFlags usageFlags,
    const VulkanDevice*       device
) {

    NB_TRY(resourceImage.createImage(
        vk::ImageType::e2D,
        format,
        extent,
        mipLevels,
        usageFlags,
        VMA_MEMORY_USAGE_GPU_ONLY,
        device
    ));

    NB_TRY(resourceImage.createImageView(
        vk::ImageViewType::e2D,
        format,
        std::nullopt,
        mipLevels,
        device
    ));

    return {};
}

Expected<void> VulkanGraphResourceManager::allocateResources(const vk::Extent2D swapchainExtent) {

    for (auto& imageEntry : _imageEntries) {

        auto& [resource, image, descriptors] = imageEntry;

        if (!image) continue;

        NB_TRY(createResourceImage(
            *image,
            VulkanTranslate::toVkFormat(resource->info.format),
            VulkanTranslate::toVkExtent3D(resource->info.size.resolve(VulkanTranslate::fromVkExtent2D(swapchainExtent))),
            resource->info.mipLevels,
            resource->usageFlags,
            _device
        ));

        NB_TRY(writeDescriptors(imageEntry));
    }

    for (auto& bufferEntry : _bufferEntries) {

        auto& [resource, buffer] = bufferEntry;

        if (!buffer) continue;

        NB_TRY(buffer->create(
            resource->info.size,
            resource->usageFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress,
            VMA_MEMORY_USAGE_GPU_ONLY,
            _device
        ));
    }

    return {};
}

Expected<void> VulkanGraphResourceManager::writeDescriptors(const ImageEntry& imageEntry) const {

    const auto usageFlags = imageEntry.resource->usageFlags;

    // Sampled image
    if (usageFlags & vk::ImageUsageFlagBits::eSampled) {
        NB_TRY(_descriptorTable->bind(
            imageEntry.descriptors,
            VulkanBindlessDescriptorBinding::SampledImage,
            VulkanDescriptorInfo::makeSampledImageInfo(*imageEntry.image, vk::ImageLayout::eShaderReadOnlyOptimal, 0)
        ));
    }

    // Storage image
    if (usageFlags & vk::ImageUsageFlagBits::eStorage) {
        NB_TRY(_descriptorTable->bind(
            imageEntry.descriptors,
            VulkanBindlessDescriptorBinding::StorageImage,
            VulkanDescriptorInfo::makeStorageImageInfo(*imageEntry.image, 0)
        ));
    }

    return {};
}

} // namespace Noble
