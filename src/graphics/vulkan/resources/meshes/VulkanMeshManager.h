#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/assets/models/Mesh.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "VulkanMesh.h"

#include "graphics/vulkan/core/VulkanCommandManager.h"
#include "graphics/vulkan/core/memory/VulkanUploader.h"

#include "graphics/vulkan/resources/buffers/VulkanBuffer.h"

#include <vector>

namespace Noble {

class VulkanMeshManager {
public:
    VulkanMeshManager()  = default;
    ~VulkanMeshManager() = default;

    VulkanMeshManager(const VulkanMeshManager&)            = delete;
    VulkanMeshManager& operator=(const VulkanMeshManager&) = delete;

    VulkanMeshManager(VulkanMeshManager&&)            = delete;
    VulkanMeshManager& operator=(VulkanMeshManager&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice& device, const VulkanCommandManager& commandManager
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] VulkanMesh* allocateMesh(const Mesh& mesh);

    [[nodiscard]] Expected<void> fillBuffers();

    [[nodiscard]] const VulkanBuffer& getVertexBuffer() const noexcept { return _vertexBuffer; }
    [[nodiscard]] const VulkanBuffer& getIndexBuffer()  const noexcept { return _indexBuffer; }

private:
    static constexpr std::size_t MAX_BATCH_SIZE = 128ULL * 1024U * 1024U; // 128 MiB

    struct PendingMesh {
        const Mesh* source;
        VulkanMesh* target;
    };

    void queryVertexBufferSize();
    void queryIndexBufferSize();

    [[nodiscard]] Expected<void> uploadMeshData();

    const VulkanDevice*         _device         = nullptr;
    const VulkanCommandManager* _commandManager = nullptr;

    VulkanUploader _uploader{};

    std::vector<PendingMesh> _pending{};

    std::vector<std::unique_ptr<VulkanMesh>> _meshes{};

    std::unordered_map<std::uint64_t, VulkanMesh*> _meshCache{};

    std::size_t _vertexBufferSize = 0;
    std::size_t _indexBufferSize  = 0;

    VulkanBuffer _vertexBuffer{};
    VulkanBuffer _indexBuffer{};
};

} // namespace Noble
