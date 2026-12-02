#include "VulkanGraphResourceManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "graphics/vulkan/rendergraph/VulkanRenderGraph.h"

#include "graphics/vulkan/resources/descriptors/VulkanDescriptorManager.h"
#include "graphics/vulkan/resources/descriptors/VulkanDescriptorSets.h"

Expected<void> VulkanGraphResourceManager::create(
    const VulkanDevice&   device,
    VulkanSamplerManager& samplerManager,
    const std::uint32_t   framesInFlight
) noexcept {
    _device         = &device;
    _samplerManager = &samplerManager;
    _framesInFlight = framesInFlight;

    VulkanSamplerId samplerId;
    TRY_ASSIGN(samplerId, samplerManager.getOrCreate({}));

    _sampler = samplerManager.getSampler(samplerId);

    // Create descriptor manager
    TRY(_descriptorManager.create(
        device.getLogicalDevice(),
        VulkanPassDescriptorBindingsInfo::makeScheme(),
        framesInFlight,
        64
    ));

    return {};
}

void VulkanGraphResourceManager::destroy() noexcept {

    _registrations.clear();

    _resources.clear();

    for (const auto& resourceImage : _resourceImages) {
        if (resourceImage) {
            resourceImage->destroy();
        }
    }

    _resourceImages.clear();

    _descriptorManager.destroy();
    _passBindings.clear();

    _device = nullptr;
}

Expected<void> VulkanGraphResourceManager::recreate(const vk::Extent2D extent) {
    // Recreate resource images
    for (const auto& resourceImage : _resourceImages) {
        if (!resourceImage) continue;

        resourceImage->destroy();

        TRY(createResourceImage(
            *resourceImage,
            resourceImage->getFormat(),
            extent,
            _device
        ));
    }

    // Re-bind descriptor sets
    rebindDescriptors();

    return {};
}

Expected<void> VulkanGraphResourceManager::createResourceImage(
    VulkanImage&        resourceImage,
    const vk::Format    format,
    const vk::Extent2D  extent,
    const VulkanDevice* device
) {
    const bool isDepth = VulkanImage::isDepthBuffer(format);

    const auto extent3D = vk::Extent3D(extent.width, extent.height, 1);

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
        .setExtent(extent3D)
        .setUsageFlags(usageFlags)
        .setAspectFlags(aspectFlags);

    TRY(resourceImage.createImage(
        vk::ImageType::e2D, format, extent3D, 1, usageFlags, VMA_MEMORY_USAGE_GPU_ONLY, device
    ));

    TRY(resourceImage.createImageView(vk::ImageViewType::e2D, format, aspectFlags, 1, device));

    return {};
}

Expected<void> VulkanGraphResourceManager::allocateResources(const vk::Extent2D extent) {

    _resources.resize(_registrations.size());
    _resourceImages.resize(_registrations.size());

    for (VulkanGraphResourceId id = 0; id < _registrations.size(); id++) {

        const auto& [descriptor, resolver] = _registrations[id];
        auto resource = std::make_unique<VulkanGraphResource>(descriptor);

        if (resolver) {
            resource->setImageResolver(resolver);

        } else {

            auto image = std::make_unique<VulkanImage>();
            TRY(createResourceImage(*image, descriptor.format, extent, _device));

            resource->setImage(image.get());

            _resourceImages[id] = std::move(image);
        }

        _resources[id] = std::move(resource);
    }

    return {};
}

Expected<const VulkanPassDescriptorBinding*> VulkanGraphResourceManager::allocateDescriptors(
    const VulkanPassDescriptor& passDescriptor
) {
    auto passBinding = std::make_unique<VulkanPassDescriptorBinding>();

    for (const auto& use : passDescriptor.resources) {
        if (use.usage != VulkanGraphResourceUsage::SampledRead) continue;

        const auto slot = _bindingMap.find(use.binding);

        if (slot == _bindingMap.end()) {
            return VK_FAIL("Pass \"" + passDescriptor.name + "\" binds \"" + use.binding + "\", which no loaded shader declares.");
        }

        passBinding->bindings.push_back({.resourceId = use.resourceId, .binding = slot->second});
    }

    TRY_ASSIGN(passBinding->sets, _descriptorManager.allocate());

    const VulkanPassDescriptorBinding* passBindingPtr = passBinding.get();

    bindDescriptors(passBindingPtr);

    _passBindings.emplace_back(std::move(passBinding));

    return Expected(passBindingPtr);
}

void VulkanGraphResourceManager::bindDescriptors(const VulkanPassDescriptorBinding* passBinding) {

    for (const auto& [resourceId, binding] : passBinding->bindings) {

        const VulkanGraphResource* resource = getResource(resourceId);
        if (!resource || !resource->image) continue;

        // Bind resource for each frame in flight
        passBinding->sets->updatePerFrameDescriptorSets(
            VulkanDescriptorInfo::makeCombinedImageSamplerInfo(
                *resource->image,
                vk::ImageLayout::eShaderReadOnlyOptimal,
                _sampler,
                binding
            )
        );
    }
}

void VulkanGraphResourceManager::rebindDescriptors() {

    for (const auto& passBinding : _passBindings) {
        bindDescriptors(passBinding.get());
    }
}
