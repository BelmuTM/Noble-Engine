#include "VulkanGraphicsPipeline.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "graphics/vulkan/resources/meshes/VulkanVertex.h"

Expected<void> VulkanGraphicsPipeline::create(
    const vk::Device& device, const VulkanGraphicsPipelineDescriptor& descriptor
) noexcept {
    _device = device;

    TRY(createPipelineLayout(device, descriptor.layout));
    TRY(createGraphicsPipeline(device, descriptor));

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

}

Expected<void> VulkanGraphicsPipeline::createGraphicsPipeline(
    const vk::Device& device, const VulkanGraphicsPipelineDescriptor& descriptor
) {
    // Color attachment state

    const auto colorBlendAttachmentState = makeColorBlendAttachmentState();

    std::vector<vk::PipelineColorBlendAttachmentState> colorBlendAttachments{};
    colorBlendAttachments.reserve(descriptor.target.colorAttachmentFormats.size());

    for (const auto& _ : descriptor.target.colorAttachmentFormats) {
        colorBlendAttachments.push_back(colorBlendAttachmentState);
    }

    // Rendering info

    vk::PipelineRenderingCreateInfo renderingInfo{};
    renderingInfo
        .setColorAttachmentFormats(descriptor.target.colorAttachmentFormats)
        .setDepthAttachmentFormat(descriptor.target.depthAttachmentFormat);

    // Vertex input state

    vk::PipelineVertexInputStateCreateInfo vertexInputState{};

    const auto& bindingDescription    = VulkanVertex::getBindingDescription();
    const auto& attributeDescriptions = VulkanVertex::getAttributeDescriptions();

    if (descriptor.state.meshVertexInput) {
        vertexInputState
            .setVertexBindingDescriptions(bindingDescription)
            .setVertexAttributeDescriptions(attributeDescriptions);
    }

    // Input assembly state

    vk::PipelineInputAssemblyStateCreateInfo inputAssemblyState{};
    inputAssemblyState
        .setPrimitiveRestartEnable(vk::False)
        .setTopology(descriptor.state.topology);
    // Viewport state

    const auto viewportState = makeViewportState();

    // Rasterization state

    vk::PipelineRasterizationStateCreateInfo rasterizationState{};
    rasterizationState
        .setDepthClampEnable(vk::False)
        .setRasterizerDiscardEnable(vk::False)
        .setPolygonMode(descriptor.state.polygonMode)
        .setCullMode(descriptor.state.cullMode)
        .setFrontFace(vk::FrontFace::eCounterClockwise)
        .setDepthBiasEnable(vk::False)
        .setLineWidth(descriptor.state.lineWidth);

    // Multisample state

    const auto multisampleState = makeMultisampleState();

    // Depth stencil state

    vk::PipelineDepthStencilStateCreateInfo depthStencilState{};
    depthStencilState
        .setDepthTestEnable(vk::True)
        .setDepthWriteEnable(descriptor.state.depthWrite)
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
        .setStages(descriptor.shaderStages)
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
