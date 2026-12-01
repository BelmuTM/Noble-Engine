#include "VulkanRenderGraph.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "graphics/vulkan/rendergraph/record/VulkanRecordContext.h"
#include "graphics/vulkan/resources/images/VulkanImageBarrier.h"

Expected<void> VulkanRenderGraph::create() noexcept {
    return {};
}

void VulkanRenderGraph::destroy() noexcept {
    _passes.clear();
}

Expected<void> VulkanRenderGraph::execute(
    const vk::CommandBuffer           commandBuffer,
    const VulkanFrameContext&         frameContext,
    const VulkanGraphResourceManager& resources
) const {
    commandBuffer.resetQueryPool(frameContext.queryPool, 0, 1);

    for (const auto& pass : _passes) {
        TRY(executePass(commandBuffer, frameContext, resources, *pass));
    }

    return {};
}

namespace {

void recordTransitions(
    const vk::CommandBuffer commandBuffer, const VulkanPass::TransitionsVector& transitions
) {
    if (transitions.empty()) return;

    std::vector<vk::ImageMemoryBarrier2> barriers{};
    barriers.reserve(transitions.size());

    for (const auto& [resource, srcState, dstState] : transitions) {

        const VulkanImage* resourceImage = resource->resolveImage();
        if (!resourceImage) continue;

        // Specify which region of the image to transition
        vk::ImageSubresourceRange subresourceRange{};
        subresourceRange
            .setAspectMask(resourceImage->getAspectFlags())
            .setBaseMipLevel(0)
            .setLevelCount(vk::RemainingMipLevels)
            .setBaseArrayLayer(0)
            .setLayerCount(vk::RemainingArrayLayers);

        barriers.push_back(
            VulkanImageBarrier::makeImageBarrier(resourceImage->handle(), subresourceRange, srcState, dstState)
        );
    }

    if (barriers.empty()) return;

    VulkanImageBarrier::executeImageBarriers(commandBuffer, barriers);
}

[[nodiscard]] vk::RenderingAttachmentInfo makeAttachmentInfo(
    const VulkanGraphResource& resource, const VulkanPassResourceUse& use
) {
    const auto [loadOp, storeOp] = use.attachment.value_or(VulkanAttachmentOps{});

    return vk::RenderingAttachmentInfo{}
        .setImageView(resource.resolveImage()->getImageView())
        .setImageLayout(VulkanGraphResource::stateForUsage(use.usage, {}).layout)
        .setLoadOp(loadOp)
        .setStoreOp(storeOp)
        .setClearValue(resource.descriptor.clearValue);
}

}

Expected<void> VulkanRenderGraph::executePass(
    vk::CommandBuffer                 commandBuffer,
    const VulkanFrameContext&         frameContext,
    const VulkanGraphResourceManager& resources,
    const VulkanPass&                 pass
) {

    VulkanPassBindings passBindings(
        pass.getDescriptorSets()
    );

    VulkanRecordContext recordContext(
        commandBuffer,
        frameContext,
        passBindings
    );

    // Transition resources for current pass
    recordTransitions(commandBuffer, pass.getEntryTransitions());

    // Attachments
    std::vector<vk::RenderingAttachmentInfo>   colorAttachments{};
    std::optional<vk::RenderingAttachmentInfo> depthAttachment{};

    for (const auto& use : pass.getPassDescriptor().resources) {

        if (!VulkanPassResourceUse::isAttachmentUsage(use.usage)) continue;

        const VulkanGraphResource* resource = resources.getResource(use.resourceId);

        if (!resource) {
            return VK_FAIL("Attachment resource ID \"" + std::to_string(use.resourceId) + "\" does not exist.");
        }

        if (!resource->resolveImage()) {
            return VK_FAIL("Attachment resource \"" + resource->descriptor.name + "\" has no image.");
        }

        const vk::RenderingAttachmentInfo attachmentInfo = makeAttachmentInfo(*resource, use);

        if (VulkanPassResourceUse::isDepthUsage(use.usage)) {
            // Depth attachment
            depthAttachment = attachmentInfo;
        } else {
            // Color attachment
            colorAttachments.push_back(attachmentInfo);
        }
    }

    // Rendering info
    vk::RenderingInfo renderingInfo{};
    renderingInfo
        .setRenderArea({{0, 0}, recordContext.extent()})
        .setLayerCount(1)
        .setColorAttachments(colorAttachments);

    if (depthAttachment) {
        renderingInfo.setPDepthAttachment(&*depthAttachment);
    }

#ifdef VULKAN_DEBUG_UTILS
    VulkanDebugger::beginLabel(commandBuffer, *frameContext.dispatchLoader, pass.getPassDescriptor().name);
#endif

    const VulkanPassDescriptor& passDescriptor = pass.getPassDescriptor();

    // Start rendering
    commandBuffer.beginRendering(renderingInfo);

    TRY(passDescriptor.record(recordContext));

    // Stop rendering
    commandBuffer.endRendering();

#ifdef VULKAN_DEBUG_UTILS
    VulkanDebugger::endLabel(commandBuffer, *frameContext.dispatchLoader);
#endif

    // Transition resources for next pass
    recordTransitions(commandBuffer, pass.getExitTransitions());

    return {};
}
