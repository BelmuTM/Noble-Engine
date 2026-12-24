#pragma once

#include "core/render/graph/GraphImageInfo.h"

#include "graphics/vulkan/resources/images/VulkanImage.h"

#include <functional>

namespace Noble {

struct VulkanGraphImage {
    GraphImageInfo info{};

    vk::ImageUsageFlags usageFlags{};

    VulkanImage* image = nullptr;

    std::function<VulkanImage*()> imageResolver;

    explicit VulkanGraphImage(GraphImageInfo _info) : info(std::move(_info)) {}

    [[nodiscard]] VulkanImage* resolveImage() const {
        if (image || !imageResolver) return image;
        return imageResolver();
    }

    VulkanGraphImage& setImage(VulkanImage* _image) noexcept { image = _image; return *this; }

    VulkanGraphImage& setImageResolver(std::function<VulkanImage*()> _imageResolver) noexcept {
        imageResolver = std::move(_imageResolver);
        return *this;
    }
};

} // namespace Noble
