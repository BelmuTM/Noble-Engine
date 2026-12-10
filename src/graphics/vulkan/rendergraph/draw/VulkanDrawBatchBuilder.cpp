#include "VulkanDrawBatchBuilder.h"

#include "graphics/vulkan/resources/materials/VulkanMaterial.h"
#include "graphics/vulkan/resources/meshes/VulkanMesh.h"

#include <algorithm>

Expected<void> VulkanDrawBatchBuilder::create(
    const VulkanDevice&        device,
    const VulkanStorageBuffer& objectBuffer,
    const std::uint32_t        framesInFlight
) noexcept {

    // Create indirection buffer
    TRY(_indirectionBuffer.create(device, framesInFlight, MAX_INSTANCES * sizeof(VulkanInstanceHandle)));

    // Create descriptor manager
    TRY(_descriptorManager.create(device.getLogicalDevice(), getDescriptorScheme(), framesInFlight, 1));

    // Allocate descriptors
    TRY_ASSIGN(_descriptorSets, _descriptorManager.allocate());

    // Update descriptors
    _descriptorSets->updatePerFrame([&](const std::uint32_t frameIndex) {
        return VulkanDescriptorInfo::makeStorageBufferInfo(objectBuffer, 0, frameIndex);
    });

    _descriptorSets->updatePerFrame([&](const std::uint32_t frameIndex) {
        return VulkanDescriptorInfo::makeStorageBufferInfo(_indirectionBuffer, 1, frameIndex);
    });

    return {};
}

void VulkanDrawBatchBuilder::destroy() noexcept {

    _indirectionBuffer.destroy();

    _descriptorManager.destroy();
}

namespace {

std::uint64_t makeSortKey(const VulkanRenderMesh& renderMesh) noexcept {
    return renderMesh.mesh->getFirstIndex();
}

vk::DrawIndexedIndirectCommand makeDrawCommand(
    const VulkanRenderMesh& renderMesh,
    const std::uint32_t     instanceCount,
    const std::uint32_t     firstInstance
) {
    const VulkanMesh& mesh = *renderMesh.mesh;

    return vk::DrawIndexedIndirectCommand{
        static_cast<std::uint32_t>(mesh.getIndices().size()),
        instanceCount,
        mesh.getFirstIndex(),
        mesh.getVertexOffset(),
        firstInstance
    };
}

}

Expected<void> VulkanDrawBatchBuilder::build(
    const std::span<const VulkanRenderItem> allItems,
    const std::span<const VulkanRenderItem> visibleItems,
    const std::uint32_t                     frameIndex
) {
    _indirection.clear();

    for (auto& [info, batches] : _drawLists) {

        batches.clear();

        if (info.drawFlags.empty()) continue;

        _entries.clear();

        const auto renderItems = info.cullMode == CullMode::None
            ? allItems
            : visibleItems;

        for (const auto& [renderMesh, handle] : renderItems) {
            if (
                !renderMesh.mesh ||
                renderMesh.mesh->getIndices().empty() ||
                !renderMesh.drawFlags.intersects(info.drawFlags)
            ) continue;

            _entries.emplace_back(makeSortKey(renderMesh), handle.objectIndex, renderMesh);
        }

        // Key sorting
        std::ranges::sort(_entries, [](const DrawEntry& first, const DrawEntry& second) {
            return first.key != second.key ? first.key < second.key : first.objectIndex < second.objectIndex;
        });

        const auto base = static_cast<std::uint32_t>(_indirection.size());

        if (base + _entries.size() > MAX_INSTANCES) {
            return VK_FAIL("Failed to build draw command batches: exceeded maximum instances.");
        }

        // Run-length encoding
        for (std::size_t i = 0; i < _entries.size();) {

            std::size_t j = i;

            while (j < _entries.size() && _entries[j].key == _entries[i].key) {
                _indirection.emplace_back(_entries[j].objectIndex, _entries[j].renderMesh.materialId);
                j++;
            }

            batches.push_back(
                makeDrawCommand(
                    _entries[i].renderMesh,
                    static_cast<std::uint32_t>(j - i),
                    base + static_cast<std::uint32_t>(i)
                )
            );

            i = j;
        }
    }

    if (!_indirection.empty()) {
        _indirectionBuffer.updateArrayMemory(frameIndex, _indirection);
    }

    return {};
}
