#include "VulkanRenderer.h"

#include "debug/Logger.h"
#include "debug/ScopeGuard.h"
#include "debug/ScopedTimer.h"
#include "core/render/types/AttachmentOps.h"
#include "core/render/types/ResourceUsage.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanTranslate.h"

#include "graphics/vulkan/rendergraph/VulkanRenderGraphBuilder.h"

#include "graphics/vulkan/rendergraph/VulkanFrameContext.h"
#include "graphics/vulkan/rendergraph/record/VulkanRecordContext.h"

namespace Noble {

namespace {
    constexpr Logger::Channel logger{"VulkanRenderer"};
}

VulkanRenderer::VulkanRenderer(const IVulkanSurfaceProvider& surfaceProvider, const std::uint32_t framesInFlight)
    : _surfaceProvider(surfaceProvider), _framesInFlight(framesInFlight) {}

Expected<void> VulkanRenderer::init(
    Extent2D             extent,
    const AssetManager&  assetManager,
    const ObjectManager& objectManager
) {

    ScopeGuard guard{[this] { shutdown(); }};

    ScopedTimer initTimer([](const std::string& name, auto duration) {
        logger.info("{} took {} ms", name, duration.count());
    });

    initTimer.start("Vulkan init");

    // Device layer context (instance, device, surface, swapchain)
    const vk::Extent2D vkExtent = VulkanTranslate::toVkExtent2D(extent);

    NB_TRY(createVulkanEntity(&context, _surfaceProvider, vkExtent));

    requestedExtent = vkExtent;

    const VulkanSurface& surface       = context.getSurface();
    const VulkanDevice&  device        = context.getDevice();
    const vk::Device&    logicalDevice = device.getLogicalDevice();

    VulkanSwapchain& swapchain = context.getSwapchain();

    // Resource managers creation
    NB_TRY(createVulkanEntity(&swapchainManager, device, swapchain, surface.handle(), _framesInFlight));
    NB_TRY(createVulkanEntity(&commandManager, device, _framesInFlight));
    NB_TRY(createVulkanEntity(&meshManager, device, commandManager));
    NB_TRY(createVulkanEntity(&imageManager, device, commandManager));
    NB_TRY(createVulkanEntity(&samplerManager, device));

    NB_TRY(createVulkanEntity(&descriptorTable, logicalDevice));

    NB_TRY(createVulkanEntity(&graphResources, device, descriptorTable));
    NB_TRY(createVulkanEntity(&frameResources, device, _framesInFlight));

    NB_TRY(createVulkanEntity(&materialManager, device, imageManager, samplerManager, descriptorTable));

    NB_TRY(createVulkanEntity(&renderObjectManager,
        VulkanRenderObjectCreateContext(
            &objectManager,
            &assetManager,
            &device,
            &meshManager,
            &materialManager,
            _framesInFlight
        )
    ));

    NB_TRY(
        createVulkanEntity(
            &drawBatchBuilder, device, renderObjectManager.getObjectBuffer(), _framesInFlight
        )
    );

    // Pipeline creation
    NB_TRY(createVulkanEntity(&shaderProgramManager, logicalDevice));
    NB_TRY(createVulkanEntity(&pipelineManager, logicalDevice));

    VulkanRenderGraphBuilder renderGraphBuilder(VulkanRenderGraphBuilderContext(renderGraph, graphResources));

    ScopedTimer renderGraphTimer("Building render graph", [](const std::string& name, auto duration) {
        logger.info("{} took {} ms", name, duration.count());
    });

    renderGraphTimer.start();

    const DrawListId opaqueDrawList = drawBatchBuilder.registerDrawList({.drawFlags = DrawFlags::Bit::Opaque, .cullMode = CullMode::Frustum});
    const DrawListId debugDrawList  = drawBatchBuilder.registerDrawList({.drawFlags = DrawFlags::Bit::Debug, .cullMode = CullMode::Frustum});

    constexpr auto colorFormat     = Format::RGBA8_Unorm;
    constexpr auto depthFormat     = Format::D32_Sfloat;
    constexpr auto compositeFormat = Format::RGBA16_Sfloat;
    constexpr auto swapchainFormat = Format::BGRA8_Srgb;

    GraphResourceId depthBuffer = graphResources.registerImage({.name = "depthBuffer", .format = depthFormat});
    GraphResourceId albedoBuffer = graphResources.registerImage({.name = "albedoBuffer", .format = colorFormat});
    GraphResourceId normalBuffer = graphResources.registerImage({.name = "normalBuffer", .format = colorFormat});
    GraphResourceId specularBuffer = graphResources.registerImage({.name = "specularBuffer", .format = colorFormat});
    GraphResourceId debugBuffer = graphResources.registerImage({.name = "debugBuffer", .format = colorFormat});
    GraphResourceId compositeBuffer = graphResources.registerImage({.name = "compositeBuffer", .format = compositeFormat});

    GraphResourceId swapchainOutput = graphResources.registerImage(
        {.name = "swapchainOutput", .format = swapchainFormat, .type = GraphResourceType::Presentation},
        [&] { return swapchain.getImage(frameResources.getImageIndex()); }
    );

    using DescriptorId = VulkanBindlessDescriptorIndex;

    DescriptorId depthBufferId;
    NB_TRY_ASSIGN(depthBufferId, graphResources.getDescriptorIndex(depthBuffer, VulkanBindlessDescriptorBinding::SampledImage));
    DescriptorId albedoBufferId;
    NB_TRY_ASSIGN(albedoBufferId, graphResources.getDescriptorIndex(albedoBuffer, VulkanBindlessDescriptorBinding::SampledImage));
    DescriptorId normalBufferId;
    NB_TRY_ASSIGN(normalBufferId, graphResources.getDescriptorIndex(normalBuffer, VulkanBindlessDescriptorBinding::SampledImage));
    DescriptorId specularBufferId;
    NB_TRY_ASSIGN(specularBufferId, graphResources.getDescriptorIndex(specularBuffer, VulkanBindlessDescriptorBinding::SampledImage));
    DescriptorId debugBufferId;
    NB_TRY_ASSIGN(debugBufferId, graphResources.getDescriptorIndex(debugBuffer, VulkanBindlessDescriptorBinding::SampledImage));

    DescriptorId compositeBufferId;
    NB_TRY_ASSIGN(compositeBufferId, graphResources.getDescriptorIndex(compositeBuffer, VulkanBindlessDescriptorBinding::SampledImage));
    DescriptorId compositeBufferStorageId;
    NB_TRY_ASSIGN(compositeBufferStorageId, graphResources.getDescriptorIndex(compositeBuffer, VulkanBindlessDescriptorBinding::StorageImage));

    VulkanPipelineId gbufferPipeline = pipelineManager.registerPipeline(
        VulkanGraphicsPipelineDefinition{
            .name = "gbuffer",
            .programPath = "mesh_render.slang",
            .state = {.depthWrite = true},
            .target = {.colorAttachmentFormats = {colorFormat, colorFormat, colorFormat}, .depthAttachmentFormat = depthFormat}
        }
    );

    VulkanPipelineId debugPipeline = pipelineManager.registerPipeline(
        VulkanGraphicsPipelineDefinition{
            .name = "debug",
            .programPath = "debug.slang",
            .state = {.topology = vk::PrimitiveTopology::eLineList, .cullMode = vk::CullModeFlagBits::eNone, .depthWrite = true},
            .target = {.colorAttachmentFormats = {colorFormat}, .depthAttachmentFormat = depthFormat}
        }
    );

    VulkanPipelineId composite0Pipeline = pipelineManager.registerPipeline(
        VulkanComputePipelineDefinition{
            .name = "composite_0",
            .programPath = "composite_0.slang"
        }
    );

    VulkanPipelineId composite1Pipeline = pipelineManager.registerPipeline(
        VulkanComputePipelineDefinition{
            .name = "composite_1",
            .programPath = "composite_1.slang"
        }
    );

    VulkanPipelineId postProcessPipeline = pipelineManager.registerPipeline(
        VulkanComputePipelineDefinition{
            .name = "post_process",
            .programPath = "post_process.slang"
        }
    );

    VulkanPipelineId finalPipeline = pipelineManager.registerPipeline(
        VulkanGraphicsPipelineDefinition{
            .name = "final",
            .programPath = "final.slang",
            .state = {.cullMode = vk::CullModeFlagBits::eNone, .meshVertexInput = false},
            .target = {.colorAttachmentFormats = {swapchainFormat}}
        }
    );

    VulkanSamplerId passSamplerId;
    NB_TRY_ASSIGN(passSamplerId, samplerManager.getOrCreate({}));

    struct GBufferData { vk::DeviceAddress materials; DrawListId drawList; };
    const GBufferData gbufferData(materialManager.getBufferAddress(), opaqueDrawList);

    const auto recordGBuffer = [gbufferPipeline, gbufferData](VulkanRecordContext& ctx) -> Expected<void> {
        ctx.beginQuery();
        ctx.bindPipeline(gbufferPipeline);
        ctx.bindGlobalDescriptors();

        ctx.pushConstant("push", gbufferData.materials);

        ctx.setViewport(); ctx.setScissor();
        ctx.bindGeometryBuffers();
        ctx.drawIndirect(gbufferData.drawList);
        ctx.endQuery();
        return {};
    };

    struct DebugData { DrawListId drawList; };
    const DebugData debugData{debugDrawList};

    const auto recordDebug = [debugPipeline, debugData](VulkanRecordContext& ctx) -> Expected<void> {
        ctx.bindPipeline(debugPipeline);
        ctx.bindGlobalDescriptors();
        ctx.setViewport(); ctx.setScissor();
        ctx.bindGeometryBuffers();
        ctx.drawIndirect(debugData.drawList);
        return {};
    };

    struct Composite0Data { std::uint32_t depth, albedo, normal, specular, composite, sampler; };
    const Composite0Data composite0Data(depthBufferId, albedoBufferId, normalBufferId, specularBufferId, compositeBufferStorageId, passSamplerId);

    const auto recordComposite0 = [composite0Pipeline, compositeBuffer, composite0Data](VulkanRecordContext& ctx) -> Expected<void> {
        ctx.bindPipeline(composite0Pipeline);
        ctx.bindGlobalDescriptors();

        ctx.pushConstant("push", composite0Data);
        ctx.dispatchThreads(ctx.imageExtent(compositeBuffer));

        return {};
    };

    struct Composite1Data { std::uint32_t depth, normal, specular, composite, sampler; };
    const Composite1Data composite1Data(depthBufferId, normalBufferId, specularBufferId, compositeBufferStorageId, passSamplerId);

    const auto recordComposite1 = [composite1Pipeline, compositeBuffer, composite1Data](VulkanRecordContext& ctx) -> Expected<void> {
        ctx.bindPipeline(composite1Pipeline);
        ctx.bindGlobalDescriptors();

        ctx.pushConstant("push", composite1Data);
        ctx.dispatchThreads(ctx.imageExtent(compositeBuffer));

        return {};
    };

    struct PostProcessData { std::uint32_t depth, albedo, normal, specular, debug, composite, sampler; };
    const PostProcessData postProcessData(depthBufferId, albedoBufferId, normalBufferId, specularBufferId, debugBufferId, compositeBufferStorageId, passSamplerId);

    const auto recordPostProcess = [postProcessPipeline, compositeBuffer, postProcessData](VulkanRecordContext& ctx) -> Expected<void> {
        ctx.bindPipeline(postProcessPipeline);
        ctx.bindGlobalDescriptors();

        ctx.pushConstant("push", postProcessData);
        ctx.dispatchThreads(ctx.imageExtent(compositeBuffer));

        return {};
    };

    struct FinalData { std::uint32_t composite, sampler; };
    const FinalData finalData(compositeBufferId, passSamplerId);

    const auto recordFinal = [finalPipeline, finalData](VulkanRecordContext& ctx) -> Expected<void> {
        ctx.bindPipeline(finalPipeline);
        ctx.bindGlobalDescriptors();

        ctx.pushConstant("push", finalData);

        ctx.setViewport(); ctx.setScissor();
        ctx.bindGeometryBuffers();
        ctx.draw(3);

        return {};
    };

    static constexpr AttachmentOps loadOps{.loadOp = AttachmentLoadOp::Load};

    renderGraphBuilder
        .addPass(
            VulkanPassInfo::Graphics("Gbuffer_Pass")
                .depthAttachment(depthBuffer)
                .colorAttachment(albedoBuffer)
                .colorAttachment(normalBuffer)
                .colorAttachment(specularBuffer)
                .execute(recordGBuffer)
        )
        .addPass(
            VulkanPassInfo::Graphics("Debug_Pass")
                .colorAttachment(debugBuffer)
                .resource({.resourceId = depthBuffer, .usage = ResourceUsage::DepthAttachment, .attachment = loadOps})
                .execute(recordDebug)
        )
        .addPass(
            VulkanPassInfo::Compute("Composite0_Pass")
                .sampledRead(depthBuffer)
                .sampledRead(albedoBuffer)
                .sampledRead(normalBuffer)
                .sampledRead(specularBuffer)
                .storageReadWrite(compositeBuffer)
                .execute(recordComposite0)
        )
        .addPass(
            VulkanPassInfo::Compute("Composite1_Pass")
                .sampledRead(depthBuffer)
                .sampledRead(normalBuffer)
                .sampledRead(specularBuffer)
                .storageReadWrite(compositeBuffer)
                .execute(recordComposite1)
        )
        .addPass(
            VulkanPassInfo::Compute("Post_Process_Pass")
                .sampledRead(depthBuffer)
                .sampledRead(albedoBuffer)
                .sampledRead(normalBuffer)
                .sampledRead(specularBuffer)
                .sampledRead(debugBuffer)
                .storageReadWrite(compositeBuffer)
                .execute(recordPostProcess)
        )
        .addPass(
            VulkanPassInfo::Graphics("Final_Pass")
                .sampledRead(compositeBuffer)
                .colorAttachment(swapchainOutput)
                .execute(recordFinal)
        );

    NB_TRY(pipelineManager.loadShaderPrograms(shaderProgramManager));

    const std::vector layouts = {
        frameResources.getDescriptorManager().getLayout(),
        drawBatchBuilder.getDescriptorManager().getLayout(),
        descriptorTable.getLayout()
    };

    NB_TRY(descriptorTable.syncSamplerDescriptors(samplerManager));

    NB_TRY(pipelineManager.createPipelines(layouts));

    NB_TRY(meshManager.fillBuffers());

    NB_TRY(renderGraphBuilder.build());

    NB_TRY(graphResources.allocateResources(swapchain.getExtent()));

    materialManager.updateMaterials();

    guard.release();

    return {};
}

void VulkanRenderer::shutdown() {

    if (context.getDevice().getLogicalDevice()) {
        VK_FIRE_AND_FORGET(context.getDevice().getLogicalDevice().waitIdle());
    }

    flushDeletionQueue();
}

Expected<void> VulkanRenderer::drawFrame(const FramePacket& frame) {

    const vk::Extent2D currentExtent = VulkanTranslate::toVkExtent2D(frame.frameUniforms.extent);

    // Minimized window
    if (currentExtent.width == 0 || currentExtent.height == 0) {
        return {};
    }

    // Resize
    if (
           swapchainDirty
        || currentExtent.width  != requestedExtent.width
        || currentExtent.height != requestedExtent.height
    ) {
        VK_TRY(context.getDevice().getLogicalDevice().waitIdle());

        NB_TRY(swapchainManager.recreateSwapchain(currentExtent));
        NB_TRY(graphResources.recreate(context.getSwapchain().getExtent()));

        requestedExtent = currentExtent;
        swapchainDirty  = false;
    }

    // Acquire
    VulkanSwapchain::SwapchainOp<std::uint32_t> imageAcquireResult;
    NB_TRY_ASSIGN(imageAcquireResult, swapchainManager.acquireNextImage(currentFrame));

    if (imageAcquireResult.status != VulkanSwapchain::Status::Success) {
        swapchainDirty = true;
    }

    if (!imageAcquireResult.value) {
        return {};
    }

    const std::uint32_t imageIndex = imageAcquireResult.value.value();

    // Frame data updates
    frameResources.update(currentFrame, imageIndex, frame);
    // Render objects update
    renderObjectManager.updateObjects(currentFrame);
    // Frustum culling
    frameCuller.cull(renderObjectManager, frame.cameraUniforms);

    // Build draw commands
    NB_TRY(
        drawBatchBuilder.build(
            renderObjectManager.getRenderItems(),
            frameCuller.getVisibleItems(),
            currentFrame
        )
    );

    // Frame rendering context
    const VulkanFrameContext frameContext{
        .extent               = context.getSwapchain().getExtent(),
        .globalSets           = {
            frameResources.getDescriptorSets()->getSet(currentFrame),
            drawBatchBuilder.getDescriptorSets()->getSet(currentFrame),
            descriptorTable.getSet()
        },
        .vertexBuffer         = meshManager.getVertexBuffer().handle(),
        .indexBuffer          = meshManager.getIndexBuffer().handle(),
        .commandsBuffer       = drawBatchBuilder.getCommandsBuffer(currentFrame),
        .queryPool            = context.getDevice().getQueryPool(),
        .dispatchLoader       = &context.getDevice().getDispatchLoader(),
        .pipelineManager      = &pipelineManager,
        .graphResourceManager = &graphResources,
        .drawBatchBuilder     = &drawBatchBuilder
    };

    // Command buffer record and submit
    const vk::CommandBuffer currentCommandBuffer = commandManager.getCommandBuffers()[currentFrame];

    NB_TRY(commandManager.record(
        currentCommandBuffer,
        [this, &frameContext](const vk::CommandBuffer cmd) -> Expected<void> {
            return renderGraph.execute(cmd, frameContext, graphResources);
        }
    ));

    // Present
    VulkanSwapchain::SwapchainOpVoid presentResult{};
    NB_TRY_ASSIGN(presentResult, swapchainManager.submitCommandBuffer(currentCommandBuffer, currentFrame, imageIndex));

    if (presentResult.status != VulkanSwapchain::Status::Success) {
        swapchainDirty = true;
    }

    currentFrame = (currentFrame + 1) % _framesInFlight;

    // Queried drawn triangles count
    NB_TRY(context.getDevice().getQueryPoolResults<std::uint64_t>(
        &primitiveCount, vk::QueryResultFlagBits::eWait | vk::QueryResultFlagBits::e64
    ));

    return {};
}

} // namespace Noble
