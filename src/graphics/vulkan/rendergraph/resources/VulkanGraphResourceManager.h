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
        VulkanSamplerManager&          samplerManager,
        VulkanBindlessDescriptorTable& descriptorTable,
        std::uint32_t                  framesInFlight
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] VulkanGraphResourceId registerImage(const VulkanGraphImageInfo& info) {
        _registrations.push_back({.info = info});
        return static_cast<VulkanGraphResourceId>(_registrations.size() - 1);
    }

    [[nodiscard]] VulkanGraphResourceId registerExternalImage(
        const VulkanGraphImageInfo& info, const std::function<VulkanImage*()>& imageResolver
    ) {
        _registrations.push_back({.info = info, .imageResolver = imageResolver});
        return static_cast<VulkanGraphResourceId>(_registrations.size() - 1);
    }

    [[nodiscard]] Expected<void> recreate(vk::Extent2D swapchainExtent) const;

    [[nodiscard]] Expected<void> allocateResources(vk::Extent2D swapchainExtent);

    [[nodiscard]] VulkanGraphImage* getResource(const VulkanGraphResourceId id) noexcept {
        return id < _entries.size() ? _entries[id].resource.get() : nullptr;
    }

    [[nodiscard]] const VulkanGraphImage* getResource(const VulkanGraphResourceId id) const noexcept {
        return id < _entries.size() ? _entries[id].resource.get() : nullptr;
    }

    [[nodiscard]] VulkanBindlessDescriptorIndex getDescriptorIndex(const VulkanGraphResourceId id) const noexcept {
        return _descriptorIndices[id];
    }

private:
    struct Registration {
        VulkanGraphImageInfo info;
        std::function<VulkanImage*()> imageResolver{};
    };

    struct Entry {
        std::unique_ptr<VulkanGraphImage> resource{};
        std::unique_ptr<VulkanImage>         image{};
    };

    [[nodiscard]] static Expected<void> createResourceImage(
        VulkanImage&        resourceImage,
        vk::Format          format,
        vk::Extent3D        extent,
        std::uint32_t       mipLevels,
        const VulkanDevice* device
    );

    const VulkanDevice* _device = nullptr;

    VulkanSamplerManager* _samplerManager = nullptr;

    VulkanBindlessDescriptorTable* _descriptorTable = nullptr;

    std::uint32_t _framesInFlight = 0;

    std::vector<Registration> _registrations{};

    std::vector<Entry> _entries{};

    std::vector<VulkanBindlessDescriptorIndex> _descriptorIndices{};
};

}
