#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"

#include "graphics/vulkan/resources/descriptors/VulkanBindlessDescriptorTable.h"
#include "graphics/vulkan/resources/samplers/VulkanSamplerManager.h"

#include "graphics/vulkan/rendergraph/nodes/VulkanPassInfo.h"
#include "graphics/vulkan/rendergraph/resources/VulkanGraphResource.h"

#include <memory>
#include <vector>

class VulkanGraphResourceManager {
public:
    using ResourcesVector = std::vector<std::unique_ptr<VulkanGraphResource>>;

    VulkanGraphResourceManager()  = default;
    ~VulkanGraphResourceManager() = default;

    VulkanGraphResourceManager(const VulkanGraphResourceManager&)            = delete;
    VulkanGraphResourceManager& operator=(const VulkanGraphResourceManager&) = delete;

    VulkanGraphResourceManager(VulkanGraphResourceManager&&)            = delete;
    VulkanGraphResourceManager& operator=(VulkanGraphResourceManager&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&                  device,
        VulkanSamplerManager&                samplerManager,
        const VulkanBindlessDescriptorTable& descriptorTable,
        std::uint32_t                        framesInFlight
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] VulkanGraphResourceId registerResource(const VulkanGraphResourceInfo& info) {
        _registrations.push_back({.info = info});
        return static_cast<VulkanGraphResourceId>(_registrations.size() - 1);
    }

    [[nodiscard]] VulkanGraphResourceId registerExternalResource(
        const VulkanGraphResourceInfo& info, const std::function<VulkanImage*()>& imageResolver
    ) {
        _registrations.push_back({.info = info, .imageResolver = imageResolver});
        return static_cast<VulkanGraphResourceId>(_registrations.size() - 1);
    }

    [[nodiscard]] Expected<void> recreate(vk::Extent2D extent) const;

    [[nodiscard]] Expected<void> allocateResources(vk::Extent2D extent);

    [[nodiscard]] const ResourcesVector& getResources() const noexcept { return _resources; }

    [[nodiscard]] VulkanGraphResource* getResource(const VulkanGraphResourceId id) noexcept {
        return id < _resources.size() ? _resources[id].get() : nullptr;
    }

    [[nodiscard]] const VulkanGraphResource* getResource(const VulkanGraphResourceId id) const noexcept {
        return id < _resources.size() ? _resources[id].get() : nullptr;
    }

private:
    struct Registration {
        VulkanGraphResourceInfo info;
        std::function<VulkanImage*()> imageResolver{};
    };

    [[nodiscard]] static Expected<void> createResourceImage(
        VulkanImage&        resourceImage,
        vk::Format          format,
        vk::Extent2D        extent,
        const VulkanDevice* device
    );

    const VulkanDevice* _device = nullptr;

    VulkanSamplerManager* _samplerManager = nullptr;

    const VulkanBindlessDescriptorTable* _descriptorTable = nullptr;

    std::uint32_t _framesInFlight = 0;

    std::vector<Registration> _registrations{};

    // Global resources cache
    ResourcesVector _resources{};

    // Instances of the images that resources hold pointers of
    std::vector<std::unique_ptr<VulkanImage>> _resourceImages{};
};
