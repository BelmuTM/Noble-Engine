#include "VulkanDebugger.h"

#include "debug/Logger.h"

#include <string>

namespace Noble::VulkanDebugger {

    std::string formatVulkanErrorMessage(const std::string& expression, const vk::Result result) {
        const auto errorCode = static_cast<std::int32_t>(result);
        return std::format("{} failed: {} (error code: {}).", expression, vk::to_string(result), errorCode);
    }

    void logVulkanError(const std::string& message) {
        Logger::error("Vulkan", message);
    }

#ifdef VULKAN_DEBUG_UTILS

    void beginLabel(
        const vk::CommandBuffer                  commandBuffer,
        const vk::detail::DispatchLoaderDynamic& dispatchLoader,
        const std::string&                       name,
        const glm::vec3&                         color
    ) {
        vk::DebugUtilsLabelEXT label{};
        label
            .setPLabelName(name.c_str())
            .setColor({color.r, color.g, color.b, 1.0f});

        commandBuffer.beginDebugUtilsLabelEXT(label, dispatchLoader);
    }

    void endLabel(const vk::CommandBuffer commandBuffer, const vk::detail::DispatchLoaderDynamic& dispatchLoader) {
        commandBuffer.endDebugUtilsLabelEXT(dispatchLoader);
    }

#else

    void beginLabel(
        vk::CommandBuffer                        commandBuffer,
        const vk::detail::DispatchLoaderDynamic& dispatchLoader,
        const std::string&                       name,
        const glm::vec3&                         color
    );

    void endLabel(vk::CommandBuffer commandBuffer, const vk::detail::DispatchLoaderDynamic& dispatchLoader);

#endif

} // namespace Noble::VulkanDebugger
