#include "VulkanMeshManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

namespace Noble {

Expected<void> VulkanMeshManager::create(
    const VulkanDevice& device, const VulkanCommandManager& commandManager
) noexcept {
    _device         = &device;
    _commandManager = &commandManager;

    NB_TRY(_uploader.create(*_device, *_commandManager, MAX_BATCH_SIZE));

    return {};
}

void VulkanMeshManager::destroy() noexcept {

    _uploader.destroy();
    _indexBuffer.destroy();
    _vertexBuffer.destroy();

    _pending.clear();
    _meshes.clear();
    _meshCache.clear();

    _device         = nullptr;
    _commandManager = nullptr;
}

VulkanMesh* VulkanMeshManager::allocateMesh(const Mesh& mesh) {

    const auto meshHash = MeshHash{}(mesh);

    if (const auto cachedMesh = _meshCache.find(meshHash); cachedMesh != _meshCache.end()) {
        return cachedMesh->second;
    }

    auto vkMesh = std::make_unique<VulkanMesh>();

    VulkanMesh* vkMeshPtr = vkMesh.get();

    vkMeshPtr->setIndexCount(mesh.getIndices().size());
    vkMeshPtr->setVertexCount(mesh.getVertices().size());
    vkMeshPtr->setOBB(mesh.getOBB());

    _pending.emplace_back(&mesh, vkMeshPtr);
    _meshes.push_back(std::move(vkMesh));

    _meshCache[meshHash] = vkMeshPtr;

    return vkMeshPtr;
}

Expected<void> VulkanMeshManager::fillBuffers() {

    queryVertexBufferSize();
    queryIndexBufferSize();

    NB_TRY(_vertexBuffer.create(
        _vertexBufferSize,
        vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
        VMA_MEMORY_USAGE_GPU_ONLY,
        _device
    ));

    NB_TRY(_indexBuffer.create(
        _indexBufferSize,
        vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
        VMA_MEMORY_USAGE_GPU_ONLY,
        _device
    ));

    NB_TRY(uploadMeshData());

    _pending.clear();

    return {};
}

void VulkanMeshManager::queryVertexBufferSize() {

    _vertexBufferSize = 0;

    for (const auto& [source, target] : _pending) {
        _vertexBufferSize += source->getVerticesByteSize();
    }
}

void VulkanMeshManager::queryIndexBufferSize() {

    _indexBufferSize = 0;

    for (const auto& [source, target] : _pending) {
        _indexBufferSize += source->getIndicesByteSize();
    }
}

Expected<void> VulkanMeshManager::uploadMeshData() {

    std::size_t vertexByteOffset = 0;
    std::size_t indexByteOffset  = 0;

    std::int32_t  vertexOffset = 0;
    std::uint32_t firstIndex   = 0;

    for (const auto& [source, target] : _pending) {

        const std::size_t verticesSize = source->getVerticesByteSize();
        const std::size_t indicesSize  = source->getIndicesByteSize();

        target->setVertexOffset(vertexOffset);
        target->setFirstIndex(firstIndex);

        NB_TRY(_uploader.uploadBuffer(_vertexBuffer, vertexByteOffset, source->getVertices().data(), verticesSize));
        NB_TRY(_uploader.uploadBuffer(_indexBuffer , indexByteOffset , source->getIndices().data() , indicesSize));

        vertexByteOffset += verticesSize;
        indexByteOffset  += indicesSize;

        vertexOffset += static_cast<std::int32_t> (source->getVertices().size());
        firstIndex   += static_cast<std::uint32_t>(source->getIndices().size());
    }

    return _uploader.flush();
}

} // namespace Noble
