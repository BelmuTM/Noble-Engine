#include "VulkanGraphicsPipeline.h"

#include "graphics/vulkan/common/VulkanDebugger.h"
#include "graphics/vulkan/common/VulkanTranslate.h"

#include "graphics/vulkan/resources/meshes/VulkanVertex.h"

namespace Noble {

Expected<void> VulkanGraphicsPipeline::create(
    const vk::Device& device, const VulkanGraphicsPipelineInfo& info
) noexcept {
    _device = device;

    NB_TRY(createPipelineLayout(device, info.layout));

    Expected<void> graphicsPipelineResult = createGraphicsPipeline(device, info);

    if (graphicsPipelineResult.failed()) {
        destroy();
        return graphicsPipelineResult;
    }

    return {};
}

/*---------------------------------------*/
/*        Pipeline State Structs         */
/*---------------------------------------*/

    namespace {

        vk::PipelineViewportStateCreateInfo makeViewportState() noexcept {
            vk::PipelineViewportStateCreateInfo info{};
            info
                .setViewportCount(1)
                .setScissorCount(1)
                .setPViewports(nullptr)
                .setPScissors(nullptr);
            return info;
        }

        vk::PipelineMultisampleStateCreateInfo makeMultisampleState() noexcept {
            vk::PipelineMultisampleStateCreateInfo info{};
            info
                .setRasterizationSamples(vk::SampleCountFlagBits::e1)
                .setSampleShadingEnable(vk::False);
            return info;
        }

        vk::PipelineColorBlendAttachmentState makeColorBlendAttachmentState() noexcept {
            vk::PipelineColorBlendAttachmentState info{};
            info
                .setColorWriteMask(
                    vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
                    vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
                )
                .setBlendEnable(vk::False)
                .setSrcColorBlendFactor(vk::BlendFactor::eSrcAlpha)
                .setDstColorBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha)
                .setColorBlendOp(vk::BlendOp::eAdd)
                .setSrcAlphaBlendFactor(vk::BlendFactor::eOne)
                .setDstAlphaBlendFactor(vk::BlendFactor::eZero)
                .setAlphaBlendOp(vk::BlendOp::eAdd);
            return info;
        }

        vk::PipelineDynamicStateCreateInfo makeDynamicState() noexcept {
            static constexpr std::array dynamicStates = {
                vk::DynamicState::eViewport,
                vk::DynamicState::eScissor
            };

            vk::PipelineDynamicStateCreateInfo info{};
            info.setDynamicStates(dynamicStates);
            return info;
        }

    } // namespace

Expected<void> VulkanGraphicsPipeline::createGraphicsPipeline(
    const vk::Device& device, const VulkanGraphicsPipelineInfo& info
) {
    constexpr vk::ShaderStageFlags graphicsStageFlags =
          vk::ShaderStageFlagBits::eVertex
        | vk::ShaderStageFlagBits::eTessellationControl
        | vk::ShaderStageFlagBits::eTessellationEvaluation
        | vk::ShaderStageFlagBits::eGeometry
        | vk::ShaderStageFlagBits::eFragment
        | vk::ShaderStageFlagBits::eTaskEXT
        | vk::ShaderStageFlagBits::eMeshEXT;

    vk::ShaderStageFlags shaderStageFlags{};

    for (const auto& shaderStageInfo : info.shaderStageInfos) {
        shaderStageFlags |= shaderStageInfo.stage;
    }

    if (shaderStageFlags & ~graphicsStageFlags) {
        return VK_FAIL("Failed to create graphics pipeline: invalid shader stage flags for graphics.");
    }

    // Color attachment state

    const auto colorBlendAttachmentState = makeColorBlendAttachmentState();

    std::vector<vk::PipelineColorBlendAttachmentState> colorBlendAttachments{};
    colorBlendAttachments.reserve(info.target.colorAttachmentFormats.size());

    for (const auto& _ : info.target.colorAttachmentFormats) {
        colorBlendAttachments.push_back(colorBlendAttachmentState);
    }

    // Rendering info

    std::vector<vk::Format> colorAttachmentFormats{};
    colorAttachmentFormats.reserve(info.target.colorAttachmentFormats.size());

    for (const auto& colorAttachmentFormat : info.target.colorAttachmentFormats) {
        colorAttachmentFormats.push_back(VulkanTranslate::toVkFormat(colorAttachmentFormat));
    }

    vk::PipelineRenderingCreateInfo renderingInfo{};
    renderingInfo
        .setColorAttachmentFormats(colorAttachmentFormats)
        .setDepthAttachmentFormat(VulkanTranslate::toVkFormat(info.target.depthAttachmentFormat));

    // Vertex input state

    vk::PipelineVertexInputStateCreateInfo vertexInputState{};

    const auto& bindingDescription    = VulkanVertex::getBindingDescription();
    const auto& attributeDescriptions = VulkanVertex::getAttributeDescriptions();

    if (info.state.meshVertexInput) {
        vertexInputState
            .setVertexBindingDescriptions(bindingDescription)
            .setVertexAttributeDescriptions(attributeDescriptions);
    }

    // Input assembly state

    vk::PipelineInputAssemblyStateCreateInfo inputAssemblyState{};
    inputAssemblyState
        .setPrimitiveRestartEnable(vk::False)
        .setTopology(info.state.topology);

    // Viewport state

    const auto viewportState = makeViewportState();

    // Rasterization state

    vk::PipelineRasterizationStateCreateInfo rasterizationState{};
    rasterizationState
        .setDepthClampEnable(vk::False)
        .setRasterizerDiscardEnable(vk::False)
        .setPolygonMode(info.state.polygonMode)
        .setCullMode(info.state.cullMode)
        .setFrontFace(vk::FrontFace::eCounterClockwise)
        .setDepthBiasEnable(vk::False)
        .setLineWidth(info.state.lineWidth);

    // Multisample state

    const auto multisampleState = makeMultisampleState();

    // Depth stencil state

    vk::PipelineDepthStencilStateCreateInfo depthStencilState{};
    depthStencilState
        .setDepthTestEnable(vk::True)
        .setDepthWriteEnable(info.state.depthWrite)
        .setDepthCompareOp(vk::CompareOp::eGreaterOrEqual)
        .setDepthBoundsTestEnable(vk::False)
        .setStencilTestEnable(vk::False);

    // Color blend state

    vk::PipelineColorBlendStateCreateInfo colorBlendState{};
    colorBlendState
        .setLogicOpEnable(vk::False)
        .setLogicOp(vk::LogicOp::eCopy)
        .setAttachments(colorBlendAttachments);

    // Dynamic state

    const auto dynamicState = makeDynamicState();

    // Pipeline info

    vk::GraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo
        .setPNext(&renderingInfo)
        .setStages(info.shaderStageInfos)
        .setPVertexInputState(&vertexInputState)
        .setPInputAssemblyState(&inputAssemblyState)
        .setPViewportState(&viewportState)
        .setPRasterizationState(&rasterizationState)
        .setPMultisampleState(&multisampleState)
        .setPDepthStencilState(&depthStencilState)
        .setPColorBlendState(&colorBlendState)
        .setPDynamicState(&dynamicState)
        .setLayout(_pipelineLayout)
        .setRenderPass(nullptr);

    VK_CREATE(_pipeline, device.createGraphicsPipeline(nullptr, pipelineInfo));

    return {};
}

} // namespace Noble
