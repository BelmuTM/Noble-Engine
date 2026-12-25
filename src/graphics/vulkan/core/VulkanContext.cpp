#include "VulkanContext.h"

#include "debug/ScopeGuard.h"

namespace Noble {

Expected<void> VulkanContext::create(const IVulkanSurfaceProvider& surfaceProvider, const vk::Extent2D extent) {

    ScopeGuard guard{[this] { destroy(); }};

    NB_TRY(createVulkanEntity(&capabilities));
    NB_TRY(createVulkanEntity(&instance, capabilities, surfaceProvider));
    NB_TRY(createVulkanEntity(&surface, instance.handle(), surfaceProvider));
    NB_TRY(createVulkanEntity(&device, capabilities, instance.handle(), surface.handle()));
    NB_TRY(createVulkanEntity(&swapchain, device, surface.handle(), extent));

    guard.release();

    return {};
}

void VulkanContext::destroy() {
    flushDeletionQueue();
}

} // namespace Noble
