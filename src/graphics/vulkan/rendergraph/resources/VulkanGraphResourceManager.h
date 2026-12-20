#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"

#include "graphics/vulkan/resources/descriptors/VulkanBindlessDescriptorTable.h"
#include "graphics/vulkan/resources/samplers/VulkanSamplerManager.h"

#include "graphics/vulkan/rendergraph/nodes/VulkanPassInfo.h"
#include "graphics/vulkan/rendergraph/resources/VulkanGraphImage.h"

#include <memory>
#include <vector>

namespace Noble {

class VulkanGraphResourceManager {
public:
    VulkanGraphResourceManager()  = default;
    ~VulkanGraphResourceManager() = default;

    VulkanGraphResourceManager(const VulkanGraphResourceManager&)            = delete;
    VulkanGraphResourceManager& operator=(const VulkanGraphResourceManager&) = delete;

    VulkanGraphResourceManager(VulkanGraphResourceManager&&)            = delete;
    VulkanGraphResourceManager& operator=(VulkanGraphResourceManager&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&            device,
        VulkanBindlessDescriptorTable& descriptorTable
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] VulkanGraphResourceId registerImage(
        const VulkanGraphImageInfo& info, const std::function<VulkanImage*()>& imageResolver = {}
    );

    [[nodiscard]] Expected<void> recreate(vk::Extent2D swapchainExtent) const;

    [[nodiscard]] Expected<void> allocateResources(vk::Extent2D swapchainExtent);

    [[nodiscard]] VulkanGraphImage* getResource(const VulkanGraphResourceId id) noexcept {
        return id < _entries.size() ? _entries[id].resource.get() : nullptr;
    }

    [[nodiscard]] const VulkanGraphImage* getResource(const VulkanGraphResourceId id) const noexcept {
        return id < _entries.size() ? _entries[id].resource.get() : nullptr;
    }

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> getDescriptorIndex(
        const VulkanGraphResourceId id, const VulkanBindlessDescriptorBinding binding
    ) const {
        return _descriptorTable->acquire(_entries[id].descriptors, binding);
    }

private:
    struct Registration {
        VulkanGraphImageInfo          info;
        std::function<VulkanImage*()> imageResolver{};
    };

    struct Entry {
        std::unique_ptr<VulkanGraphImage> resource{};
        std::unique_ptr<VulkanImage>      image{};
        VulkanBindlessHandle              descriptors{};
    };

    [[nodiscard]] static Expected<void> createResourceImage(
        VulkanImage&        resourceImage,
        vk::Format          format,
        vk::Extent3D        extent,
        std::uint32_t       mipLevels,
        vk::ImageUsageFlags usageFlags,
        const VulkanDevice* device
    );

    [[nodiscard]] Expected<void> writeDescriptors(const Entry& entry) const;

    const VulkanDevice* _device = nullptr;

    VulkanBindlessDescriptorTable* _descriptorTable = nullptr;

    std::vector<Entry> _entries{};
};

}
