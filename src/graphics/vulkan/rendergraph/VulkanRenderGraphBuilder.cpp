#include "VulkanRenderGraphBuilder.h"

#include "core/debug/ScopedTimer.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

Expected<void> VulkanRenderGraphBuilder::build() const {

    ScopedTimer renderGraphTimer("Building render graph", [](const std::string& name, auto duration) {
        Logger::info(name + " took " + std::to_string(duration.count()) + " ms");
    });

    renderGraphTimer.start();

    ResourceStates resourceStates;

    // Build passes
    for (const auto& passDescriptor : _passDescriptors) {

        VulkanPass* pass;
        TRY_ASSIGN(pass, allocatePass(passDescriptor));

        TRY(scheduleTransitions(pass, resourceStates, vk::PipelineStageFlagBits2::eFragmentShader));

        const VulkanPassDescriptorBinding* descriptorBinding = nullptr;
        TRY_ASSIGN(descriptorBinding, _context.graphResources.allocateDescriptors(pass->getPassDescriptor()));

        pass->setDescriptorSets(descriptorBinding ? descriptorBinding->sets : nullptr);
    }

    // TODO: Add validation step

    return {};
}

Expected<VulkanPass*> VulkanRenderGraphBuilder::allocatePass(
    const VulkanPassDescriptor& descriptor
) const {

    _context.renderGraph.addPass(std::make_unique<VulkanPass>(descriptor));
    return Expected(_context.renderGraph.getPasses().back().get());
}

Expected<void> VulkanRenderGraphBuilder::scheduleTransitions(
    VulkanPass* pass, ResourceStates& resourceStates, const vk::PipelineStageFlags2 shaderStages
) const {

    const auto presentState = VulkanGraphResource::stateForUsage(VulkanGraphResourceUsage::Present, {});

    std::unordered_set<VulkanGraphResourceId> usedInPass{};

    for (const auto& [resourceId, binding, usage, attachment] : pass->getPassDescriptor().resources) {

        VulkanGraphResource* resource = _context.graphResources.getResource(resourceId);

        if (!resource) {
            return VK_FAIL("Failed to resolve resource \"" + resource->descriptor.name + "\".");
        }

        if (!usedInPass.insert(resourceId).second) {
            return VK_FAIL(
                "Pass \"" + pass->getPassDescriptor().name + "\" uses resource \"" + resource->descriptor.name + "\" more than once."
            );
        }

        // A read-only attachment can't be cleared
        if (
            usage == VulkanGraphResourceUsage::DepthReadOnly &&
            attachment.value_or(VulkanAttachmentOps{}).loadOp == vk::AttachmentLoadOp::eClear
        ) {
            return VK_FAIL("Read-only depth attachment \"" + resource->descriptor.name + "\" must declare loadOp = Load.");
        }

        const auto nextState    = VulkanGraphResource::stateForUsage(usage, shaderStages);
        auto&      currentState = resourceStates.try_emplace(resource).first->second;

        if (currentState.needsBarrierTo(nextState)) {
            pass->addEntryTransition({.resource = resource, .srcState = currentState, .dstState = nextState});
        }

        // Swapchain images go back to the present layout at the end of every pass that uses them
        if (resource->descriptor.type == VulkanGraphResourceType::SwapchainOutput) {
            pass->addExitTransition({.resource = resource, .srcState = nextState, .dstState = presentState});
            currentState = presentState;

        } else {
            currentState = nextState;
        }
    }

    return {};
}
