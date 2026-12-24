#pragma once

#include "common/Math.h"

namespace Noble {

class VulkanMesh final {
public:
    VulkanMesh()  = default;
    ~VulkanMesh() = default;

    VulkanMesh(const VulkanMesh&)            = delete;
    VulkanMesh& operator=(const VulkanMesh&) = delete;

    VulkanMesh(VulkanMesh&&)            noexcept = default;
    VulkanMesh& operator=(VulkanMesh&&) noexcept = default;

    [[nodiscard]] std::uint32_t getIndexCount() const noexcept { return _indexCount; }
    [[nodiscard]] std::uint32_t getVertexCount() const noexcept { return _vertexCount; }
    [[nodiscard]] std::uint32_t getFirstIndex() const noexcept { return _firstIndex; }
    [[nodiscard]] std::int32_t getVertexOffset() const noexcept { return _vertexOffset; }

    [[nodiscard]] const Math::OBB& getOBB() const noexcept { return _obb; }

    void setIndexCount(const std::uint32_t indexCount) noexcept { _indexCount = indexCount; }
    void setVertexCount(const std::uint32_t vertexCount) noexcept { _vertexCount = vertexCount; }
    void setFirstIndex(const std::uint32_t firstIndex) noexcept { _firstIndex = firstIndex; }
    void setVertexOffset(const std::int32_t vertexOffset) noexcept { _vertexOffset = vertexOffset; }

    void setOBB(const Math::OBB& obb) noexcept { _obb = obb; }

private:
    std::uint32_t _indexCount   = 0;
    std::uint32_t _vertexCount  = 0;
    std::uint32_t _firstIndex   = 0;
    std::int32_t  _vertexOffset = 0;
    Math::OBB     _obb{};
};

} // namespace Noble
