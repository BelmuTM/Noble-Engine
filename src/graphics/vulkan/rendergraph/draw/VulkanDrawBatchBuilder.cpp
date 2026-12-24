#include "VulkanDrawBatchBuilder.h"

#include "core/debug/Logger.h"

#include "graphics/vulkan/resources/materials/VulkanMaterial.h"
#include "graphics/vulkan/resources/meshes/VulkanMesh.h"

#include <algorithm>

namespace Noble {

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
                mesh.getIndexCount(),
                instanceCount,
                mesh.getFirstIndex(),
                mesh.getVertexOffset(),
                firstInstance
            };
        }

    } // namespace

Expected<void> VulkanDrawBatchBuilder::create(
    const VulkanDevice&        device,
    const VulkanStorageBuffer& objectBuffer,
    const std::uint32_t        framesInFlight
) noexcept {

    // Create indirection buffer
    NB_TRY(_indirectionBuffer.create(device, framesInFlight, MAX_INSTANCES * sizeof(VulkanInstanceHandle)));

    // Create commands buffer
    NB_TRY(_commandsBuffer.create(
        device,
        framesInFlight,
        MAX_COMMANDS * sizeof(vk::DrawIndexedIndirectCommand),
        vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eIndirectBuffer
    ));

    // Create descriptor manager
    NB_TRY(_descriptorManager.create(device.getLogicalDevice(), getDescriptorScheme(), framesInFlight, 1));

    // Allocate descriptors
    NB_TRY_ASSIGN(_descriptorSets, _descriptorManager.allocate());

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

    _commandsBuffer.destroy();
    _indirectionBuffer.destroy();

    _descriptorManager.destroy();
}

Expected<void> VulkanDrawBatchBuilder::build(
    const std::span<const VulkanRenderItem> allItems,
    const std::span<const VulkanRenderItem> visibleItems,
    const std::uint32_t                     frameIndex
) {
    _commands.clear();
    _indirections.clear();

    for (auto& [info, firstCommand, commandCount] : _drawLists) {

        firstCommand = static_cast<std::uint32_t>(_commands.size());
        commandCount = 0;

        if (info.drawFlags.empty()) continue;

        _entries.clear();

        const auto renderItems = info.cullMode == CullMode::None
            ? allItems
            : visibleItems;

        for (const auto& [renderMesh, handle] : renderItems) {
            if (
                !renderMesh.mesh ||
                renderMesh.mesh->getIndexCount() == 0 ||
                !renderMesh.drawFlags.intersects(info.drawFlags)
            ) continue;

            _entries.emplace_back(makeSortKey(renderMesh), handle.objectIndex, renderMesh);
        }

        // Key sorting
        std::ranges::sort(_entries, [](const DrawEntry& first, const DrawEntry& second) {
            return first.key != second.key ? first.key < second.key : first.objectIndex < second.objectIndex;
        });

        const auto base = static_cast<std::uint32_t>(_indirections.size());

        if (base + _entries.size() > MAX_INSTANCES) {
            return VK_FAIL("Failed to build draw command batches: reached maximum instances ({}).", MAX_INSTANCES);
        }

        // Run-length encoding
        for (std::size_t i = 0; i < _entries.size();) {

            std::size_t j = i;

            while (j < _entries.size() && _entries[j].key == _entries[i].key) {
                _indirections.emplace_back(_entries[j].objectIndex, _entries[j].renderMesh.materialId);
                j++;
            }

            _commands.push_back(
                makeDrawCommand(
                    _entries[i].renderMesh,
                    static_cast<std::uint32_t>(j - i),
                    base + static_cast<std::uint32_t>(i)
                )
            );

            commandCount++;

            i = j;
        }
    }

    if (!_commands.empty()) {

        if (_commands.size() > MAX_COMMANDS) {
            Logger::warning(
                "Reached draw commands buffer capacity ({}), skipping all following draw commands.", MAX_COMMANDS
            );
        } else {
            _commandsBuffer.updateArrayMemory(frameIndex, _commands);
        }
    }

    if (!_indirections.empty()) {
        _indirectionBuffer.updateArrayMemory(frameIndex, _indirections);
    }

    return {};
}

} // namespace Noble
