#pragma once

#include "debug/ErrorHandling.h"

#include "core/platform/SDL/SDLWindow.h"

#include "graphics/vulkan/platform/IVulkanSurfaceProvider.h"

#include <vector>

namespace Noble {

class SDLVulkanSurfaceProvider final : public IVulkanSurfaceProvider {
public:
    explicit SDLVulkanSurfaceProvider(const SDLWindow& window) : _window(window) {}

    [[nodiscard]] std::vector<const char*> getRequiredInstanceExtensions() const override;
    [[nodiscard]] Expected<vk::SurfaceKHR> createSurface(vk::Instance instance) const override;

private:
    const SDLWindow& _window;
};

} // namespace Noble
