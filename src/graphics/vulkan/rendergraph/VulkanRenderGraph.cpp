#include "VulkanRenderGraph.h"

#include "core/render/graph/PassResourceUse.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanTranslate.h"

#include "graphics/vulkan/rendergraph/record/VulkanRecordContext.h"
#include "graphics/vulkan/resources/images/VulkanImageBarrier.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphResourceManager.h"

namespace Noble {

Expected<void> VulkanRenderGraph::execute(
    const vk::CommandBuffer           commandBuffer,
    const VulkanFrameContext&         frameContext,
    const VulkanGraphResourceManager& graphResources
) const {
    commandBuffer.resetQueryPool(frameContext.queryPool, 0, 1);

    for (const auto& pass : _passes) {
        NB_TRY(executePass(commandBuffer, frameContext, graphResources, *pass));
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
                    VulkanImageBarrier::makeImageBarrier(
                        resourceImage->handle(),
                        subresourceRange,
                        srcState,
                        dstState
                    )
                );
            }

            if (barriers.empty()) return;

            VulkanImageBarrier::executeImageBarriers(commandBuffer, barriers);
        }

        [[nodiscard]] vk::RenderingAttachmentInfo makeAttachmentInfo(
            const VulkanGraphImage& resource, const PassResourceUse& use
        ) {
            const auto [loadOp, storeOp, clearValue] = use.attachment.value_or(AttachmentOps{});

            return vk::RenderingAttachmentInfo{}
                .setImageView(resource.resolveImage()->getImageView())
                .setImageLayout(VulkanTranslate::stateForUsage(use.usage, {}).layout)
                .setLoadOp(VulkanTranslate::toVkAttachmentLoadOp(loadOp))
                .setStoreOp(VulkanTranslate::toVkAttachmentStoreOp(storeOp))
                .setClearValue(VulkanTranslate::toVkClearValue(clearValue));
        }

    } // namespace

Expected<void> VulkanRenderGraph::executePass(
    const vk::CommandBuffer           commandBuffer,
    const VulkanFrameContext&         frameContext,
    const VulkanGraphResourceManager& graphResources,
    const VulkanPass&                 pass
) {

    const VulkanPassInfo& passInfo = pass.getPassInfo();
    const bool isGraphics = passInfo.type == VulkanPassType::Graphics;

    VulkanRecordContext recordContext(commandBuffer, frameContext);

    // Transition resources for current pass
    recordTransitions(commandBuffer, pass.getEntryTransitions());

    // Rendering info
    vk::RenderingInfo renderingInfo{};

    // Attachments
    std::vector<vk::RenderingAttachmentInfo>   colorAttachments{};
    std::optional<vk::RenderingAttachmentInfo> depthAttachment{};

    if (isGraphics) {

        for (const auto& use : passInfo.resources) {

            if (!Usage::isAttachmentUsage(use.usage)) continue;

            const VulkanGraphImage* resource = graphResources.getImage(use.resourceId);

            if (!resource) {
                return VK_FAIL("Attachment resource ID {} does not exist.", use.resourceId);
            }

            if (!resource->resolveImage()) {
                return VK_FAIL("Attachment resource \"{}\" has no image.", resource->info.name);
            }

            const vk::RenderingAttachmentInfo attachmentInfo = makeAttachmentInfo(*resource, use);

            if (Usage::isDepthUsage(use.usage)) {
                // Depth attachment
                depthAttachment = attachmentInfo;
            } else {
                // Color attachment
                colorAttachments.push_back(attachmentInfo);
            }
        }
    }

    renderingInfo
        .setRenderArea({{0, 0}, frameContext.extent})
        .setLayerCount(1)
        .setColorAttachments(colorAttachments);

    if (depthAttachment) {
        renderingInfo.setPDepthAttachment(&*depthAttachment);
    }

#ifdef VULKAN_DEBUG_UTILS
    VulkanDebugger::beginLabel(commandBuffer, *frameContext.dispatchLoader, passInfo.name);
#endif

    // Start rendering
    if (isGraphics) commandBuffer.beginRendering(renderingInfo);

    NB_TRY(passInfo.record(recordContext));

    // Stop rendering
    if (isGraphics) commandBuffer.endRendering();

#ifdef VULKAN_DEBUG_UTILS
    VulkanDebugger::endLabel(commandBuffer, *frameContext.dispatchLoader);
#endif

    // Transition resources for next pass
    recordTransitions(commandBuffer, pass.getExitTransitions());

    return {};
}

} // namespace Noble
