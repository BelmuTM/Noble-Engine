#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/rendergraph/VulkanRenderGraph.h"
#include "graphics/vulkan/rendergraph/resources/VulkanGraphResourceManager.h"

namespace Noble {

struct VulkanRenderGraphBuilderContext {
    VulkanRenderGraph& renderGraph;

    VulkanGraphResourceManager& graphResources;
};

class VulkanRenderGraphBuilder {
public:
    explicit VulkanRenderGraphBuilder(const VulkanRenderGraphBuilderContext& context) : _context(context) {}

    ~VulkanRenderGraphBuilder() = default;

    VulkanRenderGraphBuilder(const VulkanRenderGraphBuilder&)            = delete;
    VulkanRenderGraphBuilder& operator=(const VulkanRenderGraphBuilder&) = delete;

    VulkanRenderGraphBuilder(VulkanRenderGraphBuilder&&)            = delete;
    VulkanRenderGraphBuilder& operator=(VulkanRenderGraphBuilder&&) = delete;

    [[nodiscard]] Expected<void> build() const;

    VulkanRenderGraphBuilder& addPass(const VulkanPassInfo& info) {
        _passDescriptors.push_back(info);
        return *this;
    }

private:
    using ResourceStates = std::unordered_map<VulkanGraphImage*, VulkanImageState>;

    [[nodiscard]] Expected<VulkanPass*> allocatePass(const VulkanPassInfo& info) const;

    [[nodiscard]] Expected<void> resolveResourceUsages(
        VulkanPass*             pass,
        ResourceStates&         resourceStates,
        vk::PipelineStageFlags2 shaderStages
    ) const;

    const VulkanRenderGraphBuilderContext _context;

    std::vector<VulkanPassInfo> _passDescriptors{};
};

} // namespace Noble
