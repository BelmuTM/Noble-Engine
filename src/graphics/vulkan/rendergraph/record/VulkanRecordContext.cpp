#include "VulkanRecordContext.h"

#include "core/debug/Logger.h"

#include "graphics/vulkan/common/VulkanTranslate.h"

#include "graphics/vulkan/pipeline/VulkanPipelineManager.h"

#include "graphics/vulkan/rendergraph/draw/VulkanDrawBatchBuilder.h"
#include "graphics/vulkan/rendergraph/resources/VulkanGraphResourceManager.h"

#include <ranges>

namespace Noble {

void VulkanRecordContext::bindPipeline(const VulkanPipelineId id) {
    assert(_frame.pipelineManager);

    _boundPipeline = _frame.pipelineManager->getPipeline(id);
    assert(_boundPipeline && "bound pipeline is null");

    _commandBuffer.bindPipeline(_boundPipeline->getBindPoint(), _boundPipeline->handle());
}

void VulkanRecordContext::bindGlobalDescriptors() const {

    _commandBuffer.bindDescriptorSets(
        _boundPipeline->getBindPoint(), _boundPipeline->getLayout(),
        BindingSlots::FrameData,
        _frame.globalSets, nullptr
    );
}

void VulkanRecordContext::bindGeometryBuffers() const {
    _commandBuffer.bindVertexBuffers(0, _frame.vertexBuffer, vk::DeviceSize{0});
    _commandBuffer.bindIndexBuffer(_frame.indexBuffer, 0, vk::IndexType::eUint32);
}

void VulkanRecordContext::draw(
    const std::uint32_t vertexCount,
    const std::uint32_t instanceCount,
    const std::uint32_t firstVertex,
    const std::uint32_t firstInstance
) const {
    assert(_boundPipeline->getBindPoint() == vk::PipelineBindPoint::eGraphics && "draw requires a graphics pipeline");

    _commandBuffer.draw(vertexCount, instanceCount, firstVertex, firstInstance);
}

void VulkanRecordContext::drawIndirect(const DrawListId drawListId) const {

    assert(_boundPipeline->getBindPoint() == vk::PipelineBindPoint::eGraphics && "draw requires a graphics pipeline");

    const auto& drawList = _frame.drawBatchBuilder->getDrawList(drawListId);

    if (drawList.commandCount == 0) return;

    _commandBuffer.drawIndexedIndirect(
        _frame.commandsBuffer,
        drawList.firstCommand * sizeof(vk::DrawIndexedIndirectCommand),
        drawList.commandCount,
        sizeof(vk::DrawIndexedIndirectCommand)
    );
}

void VulkanRecordContext::dispatch(
    const std::uint32_t groupCountX,
    const std::uint32_t groupCountY,
    const std::uint32_t groupCountZ
) const {
    assert(_boundPipeline->getBindPoint() == vk::PipelineBindPoint::eCompute && "dispatch requires a compute pipeline");

    _commandBuffer.dispatch(groupCountX, groupCountY, groupCountZ);
}

void VulkanRecordContext::dispatchThreads(
    const std::uint32_t sizeX,
    const std::uint32_t sizeY,
    const std::uint32_t sizeZ
) const {
    assert(
        _boundPipeline->getBindPoint() == vk::PipelineBindPoint::eCompute
        && "dispatchThreads requires a compute pipeline"
    );

    const auto [localX, localY, localZ] = dynamic_cast<const VulkanComputePipeline*>(_boundPipeline)->getLocalSize();

    const auto groupCount = [](const std::uint32_t n, const std::uint32_t size) {
        return (n + size - 1) / size;
    };

    dispatch(
        groupCount(sizeX, localX),
        groupCount(sizeY, localY),
        groupCount(sizeZ, localZ)
    );
}

void VulkanRecordContext::dispatchThreads(const Extent3D size) const {
    dispatchThreads(size.width, size.height, size.depth);
}

void VulkanRecordContext::setViewport() const {
    const vk::Viewport viewport{
        0.0f, 0.0f, static_cast<float>(_frame.extent.width), static_cast<float>(_frame.extent.height), 0.0f, 1.0f
    };

    _commandBuffer.setViewport(0, viewport);
}

void VulkanRecordContext::setScissor() const {
    const vk::Rect2D scissor{vk::Offset2D(0, 0), _frame.extent};

    _commandBuffer.setScissor(0, scissor);
}

void VulkanRecordContext::pushConstantRaw(
    const std::string& name, const void* data, const std::uint32_t typeSize
) const {
    const auto& ranges = _boundPipeline->getPushConstantRanges();

    const auto rangeIt = ranges.find(name);

    // Push constant not found
    if (rangeIt == ranges.end()) {

        std::string known;
        for (const auto& blockName : ranges | std::views::keys) {
            known += "\"" + blockName + "\" ";
        }

        Logger::error(
            "Push constant \"{}\" not found in the bound pipeline. Reflected blocks: {}",
            name, known.empty() ? "none" : known
        );
        assert(false);
        return;
    }

    const auto& [stageFlags, offset, size] = rangeIt->second;

    // Size mismatch
    if (size != typeSize) {
        Logger::error(
            "Push constant \"{}\" could not be updated: size mismatch (CPU-side size: {} bytes, GPU-side size: {} bytes).",
            name, typeSize, size
        );
        assert(false);
        return;
    }

    _commandBuffer.pushConstants(_boundPipeline->getLayout(), stageFlags, offset, size, data);
}

void VulkanRecordContext::beginQuery() const {
    _commandBuffer.beginQuery(_frame.queryPool, 0, {});
}

void VulkanRecordContext::endQuery() const {
    _commandBuffer.endQuery(_frame.queryPool, 0);
}

Extent3D VulkanRecordContext::imageExtent(const GraphResourceId id) const {
    assert(_frame.graphResourceManager);
    return _frame.graphResourceManager->getImage(id)->info.size.resolve(VulkanTranslate::fromVkExtent2D(_frame.extent));
}

} // namespace Noble
