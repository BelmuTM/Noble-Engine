#include "SDLVulkanSurfaceProvider.h"

#include "SDL3/SDL_vulkan.h"

namespace Noble {

std::vector<const char*> SDLVulkanSurfaceProvider::getRequiredInstanceExtensions() const {

    std::uint32_t count = 0;
    char const* const* extensions = SDL_Vulkan_GetInstanceExtensions(&count);

    if (!extensions || count == 0) {
        return {};
    }

    return {extensions, extensions + count};
}

Expected<vk::SurfaceKHR> SDLVulkanSurfaceProvider::createSurface(const vk::Instance instance) const {

    VkSurfaceKHR surface = VK_NULL_HANDLE;

    if (!SDL_Vulkan_CreateSurface(_window.nativeHandle(), instance, nullptr, &surface)) {
        return NB_FAIL("SDL_Vulkan", "Failed to create SDL Vulkan surface: {}", SDL_GetError());
    }

    return Expected(vk::SurfaceKHR(surface));
}

} // namespace Noble
