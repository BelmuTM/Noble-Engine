#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanCapabilities.h"

#include "graphics/vulkan/core/memory/VmaUsage.h"

namespace Noble {

class VulkanDevice {
public:
    const std::vector<const char*> DEVICE_EXTENSIONS = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
        VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
        VK_KHR_SPIRV_1_4_EXTENSION_NAME,
        VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME,
        VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME
    };

    VulkanDevice()  = default;
    ~VulkanDevice() = default;

    VulkanDevice(const VulkanDevice&)            = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    VulkanDevice(VulkanDevice&&)            = delete;
    VulkanDevice& operator=(VulkanDevice&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanCapabilities& capabilities,
        const vk::Instance&       instance,
        const vk::SurfaceKHR&     surface
    ) noexcept;

    void destroy() noexcept;

    struct QueueFamilyIndices {
        std::uint32_t graphicsFamily = UINT32_MAX;
        std::uint32_t presentFamily  = UINT32_MAX;
        std::uint32_t computeFamily  = UINT32_MAX;
    };

    [[nodiscard]] vk::PhysicalDevice getPhysicalDevice() const noexcept { return _physicalDevice; }
    [[nodiscard]] const vk::Device& getLogicalDevice() const noexcept { return _logicalDevice; }

    [[nodiscard]] vk::PhysicalDeviceLimits getLimits() const noexcept {
        return _physicalDevice.getProperties2().properties.limits;
    }

    [[nodiscard]] VmaAllocator getAllocator() const noexcept { return _allocator; }

    [[nodiscard]] const QueueFamilyIndices& getQueueFamilyIndices() const noexcept { return _queueFamilyIndices; }

    [[nodiscard]] vk::Queue getGraphicsQueue() const noexcept { return _graphicsQueue; }
    [[nodiscard]] vk::Queue getPresentQueue() const noexcept { return _presentQueue; }
    [[nodiscard]] vk::Queue getComputeQueue() const noexcept { return _computeQueue; }

    [[nodiscard]] vk::QueryPool getQueryPool() const noexcept { return _queryPool; }

    template<typename QueryDataType>
    [[nodiscard]] Expected<void> getQueryPoolResults(
        QueryDataType*             pData,
        const vk::QueryResultFlags flags,
        const std::uint32_t        firstQuery = 0,
        const std::uint32_t        queryCount = 1
    ) const {
        VK_TRY(_logicalDevice.getQueryPoolResults(
            _queryPool,
            firstQuery,
            queryCount,
            sizeof(QueryDataType) * queryCount,
            pData,
            sizeof(QueryDataType),
            flags
        ));

        return {};
    }

    [[nodiscard]] const vk::detail::DispatchLoaderDynamic& getDispatchLoader() const noexcept {
        return _dispatchLoader;
    }

private:
    [[nodiscard]] bool isPhysicalDeviceSuitable(vk::PhysicalDevice device) const;

    [[nodiscard]] Expected<void> pickPhysicalDevice();

    [[nodiscard]] static QueueFamilyIndices findQueueFamilies(vk::PhysicalDevice device, vk::SurfaceKHR surface);

    [[nodiscard]] Expected<void> createLogicalDevice(QueueFamilyIndices queueFamilyIndices);

    [[nodiscard]] Expected<void> createAllocator();

    [[nodiscard]] Expected<void> createQueryPool();

    const VulkanCapabilities* _capabilities = nullptr;

    vk::Instance _instance{};

    vk::PhysicalDevice _physicalDevice{};
    vk::Device         _logicalDevice{};

    VmaAllocator _allocator;

    QueueFamilyIndices _queueFamilyIndices{};

    vk::Queue _graphicsQueue{};
    vk::Queue _presentQueue{};
    vk::Queue _computeQueue{};

    vk::QueryPool _queryPool{};

    vk::detail::DispatchLoaderDynamic _dispatchLoader{};
};

} // namespace Noble
