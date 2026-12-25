#pragma once

#include "debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/platform/IVulkanSurfaceProvider.h"

namespace Noble {

class VulkanSurface {
public:
    VulkanSurface()  = default;
    ~VulkanSurface() = default;

    VulkanSurface(const VulkanSurface&)            = delete;
    VulkanSurface& operator=(const VulkanSurface&) = delete;

    VulkanSurface(VulkanSurface&&)            = delete;
    VulkanSurface& operator=(VulkanSurface&&) = delete;

    [[nodiscard]] Expected<void> create(
        const vk::Instance& instance, const IVulkanSurfaceProvider& surfaceProvider
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] vk::SurfaceKHR handle() const noexcept { return _surface; }

private:
    Expected<void> createSurface();

    const IVulkanSurfaceProvider* _surfaceProvider = nullptr;

    vk::Instance   _instance{};
    vk::SurfaceKHR _surface{};
};

} // namespace Noble
