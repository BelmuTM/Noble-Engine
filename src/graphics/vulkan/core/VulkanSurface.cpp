#include "VulkanSurface.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

Expected<void> VulkanSurface::create(
    const vk::Instance& instance, const IVulkanSurfaceProvider& surfaceProvider
) noexcept {
    _surfaceProvider = &surfaceProvider;
    _instance        = instance;

    NB_TRY(createSurface());

    return {};
}

void VulkanSurface::destroy() noexcept {

    if (_surface && _instance) {
        _instance.destroySurfaceKHR(_surface);
        _surface = VK_NULL_HANDLE;
    }

    _surfaceProvider = nullptr;
    _instance        = VK_NULL_HANDLE;
}

Expected<void> VulkanSurface::createSurface() {

    if (!_instance) {
        return VK_FAIL("Failed to create surface: instance is null.");
    }

    if (!_surfaceProvider) {
        return VK_FAIL("Failed to create surface: surface provider is null.");
    }

    NB_TRY_ASSIGN(_surface, _surfaceProvider->createSurface(_instance));

    return {};
}

} // namespace Noble
