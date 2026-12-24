#include "VulkanContext.h"

#include "core/debug/ScopeGuard.h"

namespace Noble {

Expected<void> VulkanContext::create(const Window& window) {

    ScopeGuard guard{[this] { destroy(); }};

    NB_TRY(createVulkanEntity(&capabilities));
    NB_TRY(createVulkanEntity(&instance, capabilities));
    NB_TRY(createVulkanEntity(&surface, instance.handle(), window));
    NB_TRY(createVulkanEntity(&device, capabilities, instance.handle(), surface.handle()));
    NB_TRY(createVulkanEntity(&swapchain, window, device, surface.handle()));

    guard.release();

    return {};
}

void VulkanContext::destroy() {
    flushDeletionQueue();
}

} // namespace Noble
