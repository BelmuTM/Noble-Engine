#include "VulkanGraphResourceManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "graphics/vulkan/rendergraph/VulkanRenderGraph.h"

Expected<void> VulkanGraphResourceManager::create(
    const VulkanDevice&            device,
    VulkanSamplerManager&          samplerManager,
    VulkanBindlessDescriptorTable& descriptorTable,
    const std::uint32_t            framesInFlight
) noexcept {
    _device          = &device;
    _samplerManager  = &samplerManager;
    _descriptorTable = &descriptorTable;
    _framesInFlight  = framesInFlight;

    return {};
}

void VulkanGraphResourceManager::destroy() noexcept {

    _registrations.clear();

    for (const auto& [resource, image] : _entries) {
        if (image) {
            image->destroy();
        }
    }

    _entries.clear();

    _device = nullptr;
}

Expected<void> VulkanGraphResourceManager::recreate(const vk::Extent2D swapchainExtent) const {

    for (auto& [resource, image] : _entries) {

        if (!image) continue;

        const vk::Extent3D extent = resource->info.size.resolve(swapchainExtent);

        if (extent == image->getExtent()) continue; // Fixed-size resource, or unchanged

        image->destroy();

        TRY(createResourceImage(*image, image->getFormat(), extent, _device));

        _descriptorTable->updateSampledImage(image.get(), vk::ImageLayout::eShaderReadOnlyOptimal);
    }

    return {};
}

Expected<void> VulkanGraphResourceManager::createResourceImage(
    VulkanImage&        resourceImage,
    const vk::Format    format,
    const vk::Extent3D  extent,
    const VulkanDevice* device
) {
    const bool isDepth = VulkanImage::isDepthBuffer(format);

    const vk::ImageUsageFlags usageFlags = isDepth
        ? vk::ImageUsageFlagBits::eDepthStencilAttachment | vk::ImageUsageFlagBits::eSampled
        : vk::ImageUsageFlagBits::eColorAttachment        | vk::ImageUsageFlagBits::eSampled;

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

    TRY(resourceImage.createImage(
        vk::ImageType::e2D, format, extent, 1, usageFlags, VMA_MEMORY_USAGE_GPU_ONLY, device
    ));

    TRY(resourceImage.createImageView(vk::ImageViewType::e2D, format, aspectFlags, 1, device));

    return {};
}

Expected<void> VulkanGraphResourceManager::allocateResources(const vk::Extent2D swapchainExtent) {

    _entries.resize(_registrations.size());
    _descriptorIndices.resize(_registrations.size(), 0u);

    for (VulkanGraphResourceId id = 0; id < _registrations.size(); id++) {

        const auto& [info, resolver] = _registrations[id];
        auto resource = std::make_unique<VulkanGraphResource>(info);

        if (resolver) {
            resource->setImageResolver(resolver);

        } else {

            auto image = std::make_unique<VulkanImage>();

            TRY(createResourceImage(
                *image,
                info.format,
                info.size.resolve(swapchainExtent),
                _device
            ));

            VulkanBindlessDescriptorIndex descriptorIndex;
            TRY_ASSIGN(
                descriptorIndex,
                _descriptorTable->getOrCreateSampledImage(image.get())
            );

            _descriptorIndices[id] = descriptorIndex;

            resource->setImage(image.get());

            _entries[id].image = std::move(image);
        }

        _entries[id].resource = std::move(resource);
    }

    return {};
}
