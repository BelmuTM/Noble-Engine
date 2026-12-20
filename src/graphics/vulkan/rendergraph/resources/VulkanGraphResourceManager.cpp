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

    for (const auto& entry : _entries) {
        if (entry.image) {
            entry.image->destroy();
        }
    }

    _entries.clear();

    _device = nullptr;
}

Expected<void> VulkanGraphResourceManager::recreate(const vk::Extent2D swapchainExtent) const {

    for (auto& entry : _entries) {

        auto& [resource, image, descriptors] = entry;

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

        NB_TRY(writeDescriptors(entry));
    }

    return {};
}

[[nodiscard]] GraphResourceId VulkanGraphResourceManager::registerImage(
    const GraphImageInfo& info, const std::function<VulkanImage*()>& imageResolver
) {
    const auto id = static_cast<GraphResourceId>(_entries.size());

    Entry entry{};
    entry.resource = std::make_unique<VulkanGraphImage>(info);

    // Image handle
    if (imageResolver) {

        entry.resource->setImageResolver(imageResolver);

    } else {

        entry.image = std::make_unique<VulkanImage>();
        entry.resource->setImage(entry.image.get());

        // Descriptors handle
        entry.descriptors = _descriptorTable->createHandle();
    }

    _entries.push_back(std::move(entry));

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
    const bool isDepth = VulkanImage::isDepthBuffer(format);

    vk::ImageAspectFlags aspectFlags = isDepth
        ? vk::ImageAspectFlagBits::eDepth
        : vk::ImageAspectFlagBits::eColor;

    if (isDepth && VulkanImage::hasStencilComponent(format)) {
        aspectFlags |= vk::ImageAspectFlagBits::eStencil;
    }

    resourceImage
        .setFormat(format)
        .setExtent(extent)
        .setUsageFlags(usageFlags)
        .setAspectFlags(aspectFlags);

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
        aspectFlags,
        mipLevels,
        device
    ));

    return {};
}

Expected<void> VulkanGraphResourceManager::allocateResources(const vk::Extent2D swapchainExtent) {

    for (auto& entry : _entries) {

        auto& [resource, image, descriptors] = entry;

        if (!image) continue;

        NB_TRY(createResourceImage(
            *image,
            VulkanTranslate::toVkFormat(resource->info.format),
            VulkanTranslate::toVkExtent3D(resource->info.size.resolve(VulkanTranslate::fromVkExtent2D(swapchainExtent))),
            resource->info.mipLevels,
            resource->usageFlags,
            _device
        ));

        NB_TRY(writeDescriptors(entry));
    }

    return {};
}

Expected<void> VulkanGraphResourceManager::writeDescriptors(const Entry& entry) const {

    const auto usageFlags = entry.resource->usageFlags;

    // Sampled image
    if (usageFlags & vk::ImageUsageFlagBits::eSampled) {
        NB_TRY(_descriptorTable->bind(
            entry.descriptors,
            VulkanBindlessDescriptorBinding::SampledImage,
            VulkanDescriptorInfo::makeSampledImageInfo(*entry.image, vk::ImageLayout::eShaderReadOnlyOptimal, 0)
        ));
    }

    // Storage image
    if (usageFlags & vk::ImageUsageFlagBits::eStorage) {
        NB_TRY(_descriptorTable->bind(
            entry.descriptors,
            VulkanBindlessDescriptorBinding::StorageImage,
            VulkanDescriptorInfo::makeStorageImageInfo(*entry.image, 0)
        ));
    }

    return {};
}

}
