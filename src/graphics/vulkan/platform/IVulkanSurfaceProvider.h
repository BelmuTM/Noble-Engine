#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

namespace Noble {

class IVulkanSurfaceProvider {
public:
    virtual ~IVulkanSurfaceProvider() = default;

    [[nodiscard]] virtual std::vector<const char*> getRequiredInstanceExtensions() const = 0;
    [[nodiscard]] virtual Expected<vk::SurfaceKHR> createSurface(vk::Instance instance) const = 0;
};

} // namespace Noble
