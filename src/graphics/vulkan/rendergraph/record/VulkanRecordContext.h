#pragma once

#include "core/render/draw/DrawList.h"
#include "core/render/graph/GraphResource.h"
#include "core/render/types/Extent.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/pipeline/VulkanPipeline.h"

#include "graphics/vulkan/rendergraph/VulkanFrameContext.h"

#include <string>
#include <type_traits>

namespace Noble {

class VulkanRecordContext {
public:
    VulkanRecordContext(
        const vk::CommandBuffer   commandBuffer,
        const VulkanFrameContext& frame
    ) noexcept
        :
        _commandBuffer(commandBuffer), _frame(frame)
    {}

    ~VulkanRecordContext() = default;

    VulkanRecordContext(const VulkanRecordContext&)            = delete;
    VulkanRecordContext& operator=(const VulkanRecordContext&) = delete;

    VulkanRecordContext(VulkanRecordContext&&)            = delete;
    VulkanRecordContext& operator=(VulkanRecordContext&&) = delete;

    // Binding

    void bindPipeline(VulkanPipelineId id);
    void bindGlobalDescriptors() const;

    void bindGeometryBuffers() const;

    // Drawing

    void draw(
        std::uint32_t vertexCount,
        std::uint32_t instanceCount = 1,
        std::uint32_t firstVertex   = 0,
        std::uint32_t firstInstance = 0
    ) const;

    void drawIndirect(DrawListId drawListId) const;

    // Dispatching

    void dispatch(
        std::uint32_t groupCountX = 1,
        std::uint32_t groupCountY = 1,
        std::uint32_t groupCountZ = 1
    ) const;

    void dispatchThreads(
        std::uint32_t sizeX = 1,
        std::uint32_t sizeY = 1,
        std::uint32_t sizeZ = 1
    ) const;

    void dispatchThreads(Extent3D size) const;

    // Dynamic state

    void setViewport() const;
    void setScissor() const;

    template<typename PushConstantType>
    void pushConstant(const std::string& name, const PushConstantType& value) {

        static_assert(std::is_trivially_copyable_v<PushConstantType>);

        pushConstantRaw(name, &value, static_cast<std::uint32_t>(sizeof(PushConstantType)));
    }

    // Query

    void beginQuery() const;
    void endQuery() const;

    // Getters

    [[nodiscard]] Extent3D imageExtent(GraphResourceId id) const;

private:
    void pushConstantRaw(const std::string& name, const void* data, std::uint32_t typeSize) const;

    vk::CommandBuffer _commandBuffer;

    const VulkanFrameContext& _frame;

    const VulkanPipeline* _boundPipeline = nullptr;
};

} // namespace Noble
