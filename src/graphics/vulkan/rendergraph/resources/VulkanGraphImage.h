#pragma once

#include "graphics/vulkan/resources/images/VulkanImage.h"
#include "graphics/vulkan/resources/images/VulkanImageState.h"

namespace Noble {

using VulkanGraphResourceId = std::uint32_t;

enum class VulkanGraphResourceType : std::uint8_t { Transient, External, SwapchainOutput };

enum class VulkanGraphResourceUsage : std::uint8_t {
    ColorAttachment,
    DepthAttachment,
    DepthReadOnly,
    SampledRead,
    StorageRead,
    StorageWrite,
    StorageReadWrite,
    TransferSrc,
    TransferDst,
    Present
};

struct VulkanAttachmentOps {
    vk::AttachmentLoadOp  loadOp  = vk::AttachmentLoadOp::eClear;
    vk::AttachmentStoreOp storeOp = vk::AttachmentStoreOp::eStore;
};

struct VulkanPassResourceUse {
    VulkanGraphResourceId resourceId = 0;

    VulkanGraphResourceUsage usage = VulkanGraphResourceUsage::ColorAttachment;

    std::optional<VulkanAttachmentOps> attachment;

    [[nodiscard]] static constexpr bool isAttachmentUsage(const VulkanGraphResourceUsage u) noexcept {
        return u == VulkanGraphResourceUsage::ColorAttachment
            || u == VulkanGraphResourceUsage::DepthAttachment
            || u == VulkanGraphResourceUsage::DepthReadOnly;
    }

    [[nodiscard]] static constexpr bool isDepthUsage(const VulkanGraphResourceUsage u) noexcept {
        return u == VulkanGraphResourceUsage::DepthAttachment
            || u == VulkanGraphResourceUsage::DepthReadOnly;
    }

    [[nodiscard]] static constexpr bool isWriteUsage(const VulkanGraphResourceUsage u) noexcept {
        using U = VulkanGraphResourceUsage;
        return u == U::ColorAttachment || u == U::DepthAttachment || u == U::StorageWrite
            || u == U::StorageReadWrite || u == U::TransferDst;
    }
};

struct VulkanGraphImageSize {
    enum class Mode : std::uint8_t { SwapchainRelative, Absolute };

    Mode         mode         = Mode::SwapchainRelative;
    float        scale        = 1.0f;
    vk::Extent3D absoluteSize = {1, 1, 1};

    [[nodiscard]] vk::Extent3D resolve(const vk::Extent2D swapchainExtent) const {

        if (mode == Mode::Absolute) return absoluteSize;

        return {
            std::max(1u, static_cast<std::uint32_t>(static_cast<float>(swapchainExtent.width) * scale)),
            std::max(1u, static_cast<std::uint32_t>(static_cast<float>(swapchainExtent.height) * scale)),
            1u
        };
    }
};

struct VulkanGraphImageInfo {
    std::string name = "Undefined_Image";

    vk::Format format;

    VulkanGraphImageSize size{};

    std::uint32_t mipLevels = 1;

    VulkanGraphResourceType type = VulkanGraphResourceType::Transient;

    vk::ClearValue clearValue = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);

    VulkanGraphImageInfo& setName(const std::string& _name) noexcept {
        name = _name; return *this;
    }

    VulkanGraphImageInfo& setFormat(const vk::Format _format) noexcept {
        format = _format; return *this;
    }

    VulkanGraphImageInfo& setType(const VulkanGraphResourceType _type) noexcept {
        type = _type; return *this;
    }

    VulkanGraphImageInfo& setClearValue(const vk::ClearValue _clearValue) noexcept {
        clearValue = _clearValue; return *this;
    }
};

struct VulkanGraphImage {
    VulkanGraphImageInfo info{};

    VulkanImage* image = nullptr;

    std::function<VulkanImage*()> imageResolver;

    explicit VulkanGraphImage(VulkanGraphImageInfo _info) : info(std::move(_info)) {}

    explicit operator bool() const noexcept {
        return static_cast<bool>(resolveImage());
    }

    [[nodiscard]] VulkanImage* resolveImage() const {
        if (image || !imageResolver) return image;
        return imageResolver();
    }

    VulkanGraphImage& setImage(VulkanImage* _image) noexcept { image = _image; return *this; }

    VulkanGraphImage& setImageResolver(std::function<VulkanImage*()> _imageResolver) noexcept {
        imageResolver = std::move(_imageResolver);
        return *this;
    }

    [[nodiscard]] static VulkanImageState stateForUsage(
        const VulkanGraphResourceUsage usage, const vk::PipelineStageFlags2 shaderStages
    ) {
        using Usage  = VulkanGraphResourceUsage;
        using Layout = vk::ImageLayout;
        using Stage  = vk::PipelineStageFlagBits2;
        using Access = vk::AccessFlagBits2;

        switch (usage) {

            case Usage::ColorAttachment:
                return {
                    Layout::eColorAttachmentOptimal,
                    Stage::eColorAttachmentOutput,
                    Access::eColorAttachmentRead | Access::eColorAttachmentWrite
                };

            case Usage::DepthAttachment:
                return {
                    Layout::eDepthStencilAttachmentOptimal,
                    Stage::eEarlyFragmentTests | Stage::eLateFragmentTests,
                    Access::eDepthStencilAttachmentRead | Access::eDepthStencilAttachmentWrite
                };

            case Usage::DepthReadOnly:
                return {
                    Layout::eDepthStencilReadOnlyOptimal,
                    Stage::eEarlyFragmentTests | Stage::eLateFragmentTests,
                    Access::eDepthStencilAttachmentRead
                };

            case Usage::SampledRead:
                return {Layout::eShaderReadOnlyOptimal, shaderStages, Access::eShaderSampledRead};

            case Usage::StorageRead:
                return {Layout::eGeneral, shaderStages, Access::eShaderStorageRead};

            case Usage::StorageWrite:
                return {Layout::eGeneral, shaderStages, Access::eShaderStorageWrite};

            case Usage::StorageReadWrite:
                return {Layout::eGeneral, shaderStages, Access::eShaderStorageRead | Access::eShaderStorageWrite};

            case Usage::TransferSrc:
                return {Layout::eTransferSrcOptimal, Stage::eAllTransfer, Access::eTransferRead};

            case Usage::TransferDst:
                return {Layout::eTransferDstOptimal, Stage::eAllTransfer, Access::eTransferWrite};

            case Usage::Present:
                return {Layout::ePresentSrcKHR, Stage::eAllCommands, {}};
        }

        return {};
    }
};

}
