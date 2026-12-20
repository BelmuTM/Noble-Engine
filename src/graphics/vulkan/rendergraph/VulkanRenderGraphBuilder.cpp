#include "VulkanRenderGraphBuilder.h"

#include "core/render/types/AttachmentOps.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanTranslate.h"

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

        NB_TRY(resolveResourceUsages(pass, resourceStates, pipelineStageFlags));
    }

    // TODO: Add validation step

    return {};
}

Expected<VulkanPass*> VulkanRenderGraphBuilder::allocatePass(const VulkanPassInfo& info) const {
    _context.renderGraph.addPass(std::make_unique<VulkanPass>(info));
    return Expected(_context.renderGraph.getPasses().back().get());
}

Expected<void> VulkanRenderGraphBuilder::resolveResourceUsages(
    VulkanPass*                   pass,
    ResourceStates&               resourceStates,
    const vk::PipelineStageFlags2 shaderStages
) const {

    const VulkanPassInfo& passInfo = pass->getPassInfo();

    const auto presentState = VulkanTranslate::stateForUsage(ResourceUsage::Present, {});

    std::unordered_set<GraphResourceId> usedInPass{};

    for (const auto& [resourceId, usage, attachment] : passInfo.resources) {

        VulkanGraphImage* resource = _context.graphResources.getResource(resourceId);

        if (!resource) {
            return VK_FAIL("Pass \"" + passInfo.name + "\" uses an unregistered resource with ID \"" + std::to_string(resourceId) + "\".");
        }

        if (!usedInPass.insert(resourceId).second) {
            return VK_FAIL("Pass \"" + passInfo.name + "\" uses resource \"" + resource->info.name + "\" more than once.");
        }

        // A read-only attachment can't be cleared
        if (
            usage == ResourceUsage::DepthReadOnly &&
            attachment.value_or(AttachmentOps{}).loadOp == AttachmentLoadOp::Clear
        ) {
            return VK_FAIL("Read-only depth attachment \"" + resource->info.name + "\" must declare loadOp = Load.");
        }

        // Image usage flags combination

        resource->usageFlags |= VulkanTranslate::toVkImageUsageFlags(usage);

        // Transitions scheduling

        const auto nextState    = VulkanTranslate::stateForUsage(usage, shaderStages);
        auto&      currentState = resourceStates.try_emplace(resource).first->second;

        if (currentState.needsBarrierTo(nextState)) {
            pass->addEntryTransition({.resource = resource, .srcState = currentState, .dstState = nextState});
        }

        // Swapchain images go back to the present layout at the end of every pass that uses them
        if (resource->info.type == GraphResourceType::Presentation) {
            pass->addExitTransition({.resource = resource, .srcState = nextState, .dstState = presentState});
            currentState = presentState;

        } else {
            currentState = nextState;
        }
    }

    return {};
}

}
