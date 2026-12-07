#pragma once

#include "core/render/DrawList.h"

#include "graphics/vulkan/rendergraph/draw/VulkanRenderItem.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphResourceManager.h"

#include "graphics/vulkan/resources/descriptors/VulkanDescriptorManager.h"
#include "graphics/vulkan/resources/meshes/VulkanRenderMesh.h"

#include <memory>
#include <span>
#include <vector>

using VulkanDrawBatchVector = std::vector<vk::DrawIndexedIndirectCommand>;

class VulkanDrawBatchBuilder {
public:
    static constexpr std::uint32_t MAX_INSTANCES = 5'000'000;

    VulkanDrawBatchBuilder()  = default;
    ~VulkanDrawBatchBuilder() = default;

    VulkanDrawBatchBuilder(const VulkanDrawBatchBuilder&)            = delete;
    VulkanDrawBatchBuilder& operator=(const VulkanDrawBatchBuilder&) = delete;

    VulkanDrawBatchBuilder(VulkanDrawBatchBuilder&&)            = delete;
    VulkanDrawBatchBuilder& operator=(VulkanDrawBatchBuilder&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&        device,
        const VulkanStorageBuffer& objectBuffer,
        std::uint32_t              framesInFlight
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] DrawListId registerDrawList(const DrawListInfo& info) {

        for (DrawListId id = 0; id < _drawLists.size(); id++) {
            if (_drawLists[id].info == info) return id;
        }

        _drawLists.push_back({.info = info});

        return static_cast<DrawListId>(_drawLists.size() - 1);
    }

    [[nodiscard]] Expected<void> build(
        std::span<const VulkanRenderItem> allItems,
        std::span<const VulkanRenderItem> visibleItems,
        std::uint32_t                     frameIndex
   );

    [[nodiscard]] const VulkanDrawBatchVector& getDrawList(const DrawListId id) const {
        static constexpr VulkanDrawBatchVector empty{};
        return id < _drawLists.size() ? _drawLists[id].batches : empty;
    }

    [[nodiscard]] static VulkanDescriptorScheme getDescriptorScheme() noexcept {
        return {
            {.binding = 0, .type = vk::DescriptorType::eStorageBuffer, .stageFlags = vk::ShaderStageFlagBits::eVertex},
            {.binding = 1, .type = vk::DescriptorType::eStorageBuffer, .stageFlags = vk::ShaderStageFlagBits::eVertex}
        };
    }

    [[nodiscard]] const VulkanDescriptorManager& getDescriptorManager() const noexcept { return _descriptorManager; }

    [[nodiscard]] const VulkanDescriptorSets* getDescriptorSets() const noexcept { return _descriptors; }

private:
    struct DrawList {
        DrawListInfo info;
        VulkanDrawBatchVector batches;
    };

    struct DrawEntry {
        std::uint64_t key = 0;
        std::uint32_t objectIndex = 0;

        VulkanRenderMesh renderMesh{};
    };

    std::vector<DrawList>  _drawLists{};
    std::vector<DrawEntry> _entries{};

    std::vector<VulkanInstanceHandle> _indirection{};
    VulkanStorageBuffer               _indirectionBuffer{};

    VulkanDescriptorManager _descriptorManager{};
    VulkanDescriptorSets*   _descriptors = nullptr;
};
