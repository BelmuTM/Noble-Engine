#pragma once

#include "debug/ErrorHandling.h"

#include "graphics/vulkan/core/VulkanContext.h"
#include "graphics/vulkan/core/VulkanSynchronization.h"

namespace Noble {

class VulkanSwapchainManager {
public:
    VulkanSwapchainManager()  = default;
    ~VulkanSwapchainManager() = default;

    VulkanSwapchainManager(const VulkanSwapchainManager&)            = delete;
    VulkanSwapchainManager& operator=(const VulkanSwapchainManager&) = delete;

    VulkanSwapchainManager(VulkanSwapchainManager&&)            = delete;
    VulkanSwapchainManager& operator=(VulkanSwapchainManager&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&  device,
        VulkanSwapchain&     swapchain,
        vk::SurfaceKHR       surface,
        std::uint32_t        framesInFlight
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] Expected<void> recreateSwapchain(vk::Extent2D extent);

    [[nodiscard]] Expected<VulkanSwapchain::SwapchainOp<uint32_t>> acquireNextImage(std::uint32_t frameIndex);

    [[nodiscard]] Expected<VulkanSwapchain::SwapchainOpVoid> submitCommandBuffer(
        vk::CommandBuffer commandBuffer,
        std::uint32_t     frameIndex,
        std::uint32_t     imageIndex
    ) const;

private:
    [[nodiscard]] Expected<void> waitForImageFence(std::uint32_t frameIndex, std::uint32_t imageIndex);

    const VulkanDevice*  _device    = nullptr;
    VulkanSwapchain*     _swapchain = nullptr;

    vk::SurfaceKHR _surface{};

    VulkanSynchronization _syncObjects{};

    std::uint32_t _framesInFlight = 0;
};

} // namespace Noble
