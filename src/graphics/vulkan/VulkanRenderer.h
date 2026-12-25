#pragma once

#include "debug/ErrorHandling.h"

#include "graphics/IRenderer.h"

#include "graphics/vulkan/common/VulkanEntityOwner.h"

#include "graphics/vulkan/platform/IVulkanSurfaceProvider.h"

#include "graphics/vulkan/core/VulkanCommandManager.h"
#include "graphics/vulkan/core/VulkanContext.h"
#include "graphics/vulkan/core/VulkanSwapchainManager.h"

#include "graphics/vulkan/resources/frame/VulkanFrameResources.h"
#include "graphics/vulkan/resources/images/VulkanImageManager.h"
#include "graphics/vulkan/resources/materials/VulkanMaterialManager.h"
#include "graphics/vulkan/resources/meshes/VulkanMeshManager.h"
#include "graphics/vulkan/resources/objects/VulkanRenderObjectManager.h"
#include "graphics/vulkan/resources/samplers/VulkanSamplerManager.h"

#include "graphics/vulkan/resources/descriptors/VulkanBindlessDescriptorTable.h"

#include "graphics/vulkan/pipeline/VulkanPipelineManager.h"
#include "graphics/vulkan/pipeline/shaders/VulkanShaderProgramManager.h"

#include "graphics/vulkan/rendergraph/VulkanRenderGraph.h"
#include "graphics/vulkan/rendergraph/draw/VulkanDrawBatchBuilder.h"
#include "graphics/vulkan/rendergraph/draw/VulkanFrameCuller.h"
#include "graphics/vulkan/rendergraph/resources/VulkanGraphResourceManager.h"

namespace Noble {

class VulkanRenderer final : public IRenderer, public VulkanEntityOwner<VulkanRenderer> {
public:
    explicit VulkanRenderer(const IVulkanSurfaceProvider& surfaceProvider, std::uint32_t framesInFlight = 2);

    [[nodiscard]] Expected<void> init(
        Extent2D             extent,
        const AssetManager&  assetManager,
        const ObjectManager& objectManager
    ) override;

    void shutdown() override;

    Expected<void> drawFrame(const FramePacket& frame) override;

    std::uint64_t primitiveCount = 0;

private:
    const IVulkanSurfaceProvider& _surfaceProvider;

    std::uint32_t _framesInFlight = 0;

    unsigned int currentFrame = 0;

    vk::Extent2D requestedExtent{};
    bool         swapchainDirty = false;

    VulkanContext context{};

    VulkanSwapchainManager swapchainManager{};

    VulkanCommandManager commandManager{};

    VulkanMeshManager meshManager{};

    VulkanImageManager   imageManager{};
    VulkanSamplerManager samplerManager{};

    VulkanBindlessDescriptorTable descriptorTable{};

    VulkanFrameResources       frameResources{};
    VulkanGraphResourceManager graphResources{};

    VulkanMaterialManager     materialManager{};
    VulkanRenderObjectManager renderObjectManager{};

    VulkanFrameCuller      frameCuller{};
    VulkanDrawBatchBuilder drawBatchBuilder{};

    VulkanShaderProgramManager shaderProgramManager{};
    VulkanPipelineManager      pipelineManager{};

    VulkanRenderGraph renderGraph{};
};

} // namespace Noble
