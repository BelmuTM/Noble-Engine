#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"

#include "graphics/vulkan/rendergraph/nodes/VulkanPassInfo.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphImage.h"
#include "graphics/vulkan/rendergraph/resources/VulkanGraphBuffer.h"

#include "graphics/vulkan/resources/descriptors/VulkanBindlessDescriptorTable.h"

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

    [[nodiscard]] GraphResourceId registerImage(
        const GraphImageInfo& info, const std::function<VulkanImage*()>& imageResolver = {}
    );

    [[nodiscard]] GraphResourceId registerBuffer(
        const GraphBufferInfo& info, const std::function<VulkanBuffer*()>& bufferResolver = {}
    );

    [[nodiscard]] Expected<void> recreate(vk::Extent2D swapchainExtent) const;

    [[nodiscard]] Expected<void> allocateResources(vk::Extent2D swapchainExtent);

    [[nodiscard]] VulkanGraphImage* getImage(const GraphResourceId id) noexcept {
        return id < _imageEntries.size() ? _imageEntries[id].resource.get() : nullptr;
    }

    [[nodiscard]] const VulkanGraphImage* getImage(const GraphResourceId id) const noexcept {
        return id < _imageEntries.size() ? _imageEntries[id].resource.get() : nullptr;
    }

    [[nodiscard]] VulkanGraphBuffer* getBuffer(const GraphResourceId id) noexcept {
        return id < _bufferEntries.size() ? _bufferEntries[id].resource.get() : nullptr;
    }

    [[nodiscard]] const VulkanGraphBuffer* getBuffer(const GraphResourceId id) const noexcept {
        return id < _bufferEntries.size() ? _bufferEntries[id].resource.get() : nullptr;
    }

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> getDescriptorIndex(
        const GraphResourceId id, const VulkanBindlessDescriptorBinding binding
    ) const {
        return _descriptorTable->acquire(_imageEntries[id].descriptors, binding);
    }

private:
    // TODO: Shared ID space
    struct ImageEntry {
        std::unique_ptr<VulkanGraphImage> resource{};
        std::unique_ptr<VulkanImage>      image{};
        VulkanBindlessHandle              descriptors{};
    };

    struct BufferEntry {
        std::unique_ptr<VulkanGraphBuffer> resource{};
        std::unique_ptr<VulkanBuffer>      buffer{};
    };

    [[nodiscard]] static Expected<void> createResourceImage(
        VulkanImage&        resourceImage,
        vk::Format          format,
        vk::Extent3D        extent,
        std::uint32_t       mipLevels,
        vk::ImageUsageFlags usageFlags,
        const VulkanDevice* device
    );

    [[nodiscard]] Expected<void> writeDescriptors(const ImageEntry& imageEntry) const;

    const VulkanDevice* _device = nullptr;

    VulkanBindlessDescriptorTable* _descriptorTable = nullptr;

    std::vector<ImageEntry>  _imageEntries{};
    std::vector<BufferEntry> _bufferEntries{};
};

} // namespace Noble
