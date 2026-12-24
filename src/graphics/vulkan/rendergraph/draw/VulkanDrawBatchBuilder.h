#pragma once

#include "core/render/draw/DrawList.h"

#include "graphics/vulkan/rendergraph/draw/VulkanRenderItem.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphResourceManager.h"

#include "graphics/vulkan/resources/descriptors/VulkanDescriptorManager.h"
#include "graphics/vulkan/resources/meshes/VulkanRenderMesh.h"

#include <span>
#include <vector>

namespace Noble {

class VulkanDrawBatchBuilder {
public:
    struct DrawList {
        DrawListInfo info;
        std::uint32_t firstCommand;
        std::uint32_t commandCount;
    };

    static constexpr std::uint32_t MAX_INSTANCES = 5'000'000;

    static constexpr std::uint32_t MAX_COMMANDS = 100'000;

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

    [[nodiscard]] const DrawList& getDrawList(const DrawListId id) const {
        return _drawLists[id];
    }

    [[nodiscard]] vk::Buffer getCommandsBuffer(const std::uint32_t frameIndex) const {
        return _commandsBuffer.getBuffer(frameIndex).handle();
    }

    [[nodiscard]] static VulkanDescriptorScheme getDescriptorScheme() noexcept {
        return {
            {.binding = 0, .type = vk::DescriptorType::eStorageBuffer, .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eCompute},
            {.binding = 1, .type = vk::DescriptorType::eStorageBuffer, .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eCompute}
        };
    }

    [[nodiscard]] const VulkanDescriptorManager& getDescriptorManager() const noexcept { return _descriptorManager; }

    [[nodiscard]] const VulkanDescriptorSets* getDescriptorSets() const noexcept { return _descriptorSets; }

private:
    struct DrawEntry {
        std::uint64_t key = 0;
        std::uint32_t objectIndex = 0;

        VulkanRenderMesh renderMesh{};
    };

    std::vector<DrawList>  _drawLists{};
    std::vector<DrawEntry> _entries{};

    std::vector<vk::DrawIndexedIndirectCommand> _commands{};
    VulkanStorageBuffer                         _commandsBuffer{};

    std::vector<VulkanInstanceHandle> _indirections{};
    VulkanStorageBuffer               _indirectionBuffer{};

    VulkanDescriptorManager _descriptorManager{};
    VulkanDescriptorSets*   _descriptorSets = nullptr;
};

} // namespace Noble
