#include "VulkanRenderGraphBuilder.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include <unordered_set>

namespace Noble {

Expected<void> VulkanRenderGraphBuilder::build() const {

    ResourceStates resourceStates;

    // Build passes
    for (const auto& passDescriptor : _passDescriptors) {

        VulkanPass* pass;
        NB_TRY_ASSIGN(pass, allocatePass(passDescriptor));

        const vk::PipelineStageFlags2 pipelineStageFlags = passDescriptor.type == VulkanPassType::Graphics
            ? vk::PipelineStageFlagBits2::eFragmentShader
            : vk::PipelineStageFlagBits2::eComputeShader;

        NB_TRY(scheduleTransitions(pass, resourceStates, pipelineStageFlags));
    }

    // TODO: Add validation step

    return {};
}

Expected<VulkanPass*> VulkanRenderGraphBuilder::allocatePass(const VulkanPassInfo& info) const {
    _context.renderGraph.addPass(std::make_unique<VulkanPass>(info));
    return Expected(_context.renderGraph.getPasses().back().get());
}

Expected<void> VulkanRenderGraphBuilder::scheduleTransitions(
    VulkanPass* pass, ResourceStates& resourceStates, const vk::PipelineStageFlags2 shaderStages
) const {

    const auto presentState = VulkanGraphImage::stateForUsage(VulkanGraphResourceUsage::Present, {});

    std::unordered_set<VulkanGraphResourceId> usedInPass{};

    for (const auto& [resourceId, usage, attachment] : pass->getPassInfo().resources) {

        VulkanGraphImage* resource = _context.graphResources.getResource(resourceId);

        if (!resource) {
            return VK_FAIL("Failed to resolve resource ID \"" + std::to_string(resourceId) + "\".");
        }

        if (!usedInPass.insert(resourceId).second) {
            return VK_FAIL(
                "Pass \"" + pass->getPassInfo().name + "\" uses resource \"" + resource->info.name + "\" more than once."
            );
        }

        // A read-only attachment can't be cleared
        if (
            usage == VulkanGraphResourceUsage::DepthReadOnly &&
            attachment.value_or(VulkanAttachmentOps{}).loadOp == vk::AttachmentLoadOp::eClear
        ) {
            return VK_FAIL("Read-only depth attachment \"" + resource->info.name + "\" must declare loadOp = Load.");
        }

        const auto nextState    = VulkanGraphImage::stateForUsage(usage, shaderStages);
        auto&      currentState = resourceStates.try_emplace(resource).first->second;

        if (currentState.needsBarrierTo(nextState)) {
            pass->addEntryTransition({.resource = resource, .srcState = currentState, .dstState = nextState});
        }

        // Swapchain images go back to the present layout at the end of every pass that uses them
        if (resource->info.type == VulkanGraphResourceType::SwapchainOutput) {
            pass->addExitTransition({.resource = resource, .srcState = nextState, .dstState = presentState});
            currentState = presentState;

        } else {
            currentState = nextState;
        }
    }

    return {};
}

}
