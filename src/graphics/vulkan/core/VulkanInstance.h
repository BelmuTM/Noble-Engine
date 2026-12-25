#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanCapabilities.h"
#include "graphics/vulkan/platform/IVulkanSurfaceProvider.h"

#include <vector>

namespace Noble {

class VulkanInstance {
public:
    const std::vector<const char*> INSTANCE_EXTENSIONS = {
#ifdef VULKAN_VALIDATION_LAYERS_ENABLED
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
#endif
    };

    VulkanInstance()  = default;
    ~VulkanInstance() = default;

    VulkanInstance(const VulkanInstance&)            = delete;
    VulkanInstance& operator=(const VulkanInstance&) = delete;

    VulkanInstance(VulkanInstance&&)            = delete;
    VulkanInstance& operator=(VulkanInstance&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanCapabilities& capabilities, const IVulkanSurfaceProvider& surfaceProvider
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] vk::Instance handle() const noexcept { return _instance; }

private:
    [[nodiscard]] std::vector<const char*> getRequiredExtensions() const;

    Expected<void> createInstance();

#ifdef VULKAN_VALIDATION_LAYERS_ENABLED

    Expected<void> setupDebugMessenger();

    static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT      severity,
        vk::DebugUtilsMessageTypeFlagsEXT             type,
        const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void*
    );

#endif

    const VulkanCapabilities*     _capabilities    = nullptr;
    const IVulkanSurfaceProvider* _surfaceProvider = nullptr;

    vk::Instance               _instance{};
    vk::DebugUtilsMessengerEXT _debugMessenger{};

    vk::detail::DispatchLoaderDynamic _dispatchLoader{};
};

} // namespace Noble
