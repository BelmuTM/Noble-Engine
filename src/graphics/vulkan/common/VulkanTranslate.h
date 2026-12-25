#pragma once

#include "core/assets/shaders/ShaderAsset.h"
#include "core/render/types/AttachmentOps.h"
#include "core/render/types/Extent.h"
#include "core/render/types/Format.h"
#include "core/render/types/ResourceUsage.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/resources/images/VulkanImageState.h"

#include <utility>

namespace Noble::VulkanTranslate {

    // Format

    [[nodiscard]] constexpr vk::Format toVkFormat(const Format format) noexcept {
        using F = vk::Format;

        switch (format) {
            case Format::R8_Unorm:           return F::eR8Unorm;
            case Format::RG8_Unorm:          return F::eR8G8Unorm;
            case Format::RGB8_Unorm:         return F::eR8G8B8Unorm;
            case Format::RGBA8_Unorm:        return F::eR8G8B8A8Unorm;
            case Format::BGRA8_Unorm:        return F::eB8G8R8A8Unorm;

            case Format::R8_Srgb:            return F::eR8Srgb;
            case Format::RG8_Srgb:           return F::eR8G8Srgb;
            case Format::RGB8_Srgb:          return F::eR8G8B8Srgb;
            case Format::RGBA8_Srgb:         return F::eR8G8B8A8Srgb;
            case Format::BGRA8_Srgb:         return F::eB8G8R8A8Srgb;

            case Format::R16_Sfloat:         return F::eR16Sfloat;
            case Format::RG16_Sfloat:        return F::eR16G16Sfloat;
            case Format::RGB16_Sfloat:       return F::eR16G16B16Sfloat;
            case Format::RGBA16_Sfloat:      return F::eR16G16B16A16Sfloat;

            case Format::R32_Sfloat:         return F::eR32Sfloat;
            case Format::RG32_Sfloat:        return F::eR32G32Sfloat;
            case Format::RGB32_Sfloat:       return F::eR32G32B32Sfloat;
            case Format::RGBA32_Sfloat:      return F::eR32G32B32A32Sfloat;

            case Format::D16_Unorm:          return F::eD16Unorm;
            case Format::D32_Sfloat:         return F::eD32Sfloat;
            case Format::D16_Unorm_S8_Uint:  return F::eD16UnormS8Uint;
            case Format::D24_Unorm_S8_Uint:  return F::eD24UnormS8Uint;
            case Format::D32_Sfloat_S8_Uint: return F::eD32SfloatS8Uint;

            default:                         return F::eUndefined;
        }
    }

    [[nodiscard]] constexpr Format fromVkFormat(const vk::Format format) noexcept {
        using F = vk::Format;

        switch (format) {
            case F::eR8Unorm:            return Format::R8_Unorm;
            case F::eR8G8Unorm:          return Format::RG8_Unorm;
            case F::eR8G8B8Unorm:        return Format::RGB8_Unorm;
            case F::eR8G8B8A8Unorm:      return Format::RGBA8_Unorm;
            case F::eB8G8R8A8Unorm:      return Format::BGRA8_Unorm;

            case F::eR8Srgb:             return Format::R8_Srgb;
            case F::eR8G8Srgb:           return Format::RG8_Srgb;
            case F::eR8G8B8Srgb:         return Format::RGB8_Srgb;
            case F::eR8G8B8A8Srgb:       return Format::RGBA8_Srgb;
            case F::eB8G8R8A8Srgb:       return Format::BGRA8_Srgb;

            case F::eR16Sfloat:          return Format::R16_Sfloat;
            case F::eR16G16Sfloat:       return Format::RG16_Sfloat;
            case F::eR16G16B16Sfloat:    return Format::RGB16_Sfloat;
            case F::eR16G16B16A16Sfloat: return Format::RGBA16_Sfloat;

            case F::eR32Sfloat:          return Format::R32_Sfloat;
            case F::eR32G32Sfloat:       return Format::RG32_Sfloat;
            case F::eR32G32B32Sfloat:    return Format::RGB32_Sfloat;
            case F::eR32G32B32A32Sfloat: return Format::RGBA32_Sfloat;

            case F::eD16Unorm:           return Format::D16_Unorm;
            case F::eD32Sfloat:          return Format::D32_Sfloat;
            case F::eD16UnormS8Uint:     return Format::D16_Unorm_S8_Uint;
            case F::eD24UnormS8Uint:     return Format::D24_Unorm_S8_Uint;
            case F::eD32SfloatS8Uint:    return Format::D32_Sfloat_S8_Uint;

            default:                     return Format::Undefined;
        }
    }

    static_assert([] {
        for (std::uint8_t i = 1; i < std::to_underlying(Format::Count); i++) {

            const auto format = static_cast<Format>(i);
            if (fromVkFormat(toVkFormat(format)) != format) return false;
        }
        return true;
    }(), "Format <-> vk::Format mapping is not a bijection");

    // Extent

    [[nodiscard]] constexpr vk::Extent2D toVkExtent2D(const Extent2D extent2D) noexcept {
        return vk::Extent2D{extent2D.width, extent2D.height};
    }

    [[nodiscard]] constexpr Extent2D fromVkExtent2D(const vk::Extent2D extent2D) noexcept {
        return Extent2D(extent2D.width, extent2D.height);
    }

    [[nodiscard]] constexpr vk::Extent3D toVkExtent3D(const Extent3D extent3D) noexcept {
        return vk::Extent3D{extent3D.width, extent3D.height, extent3D.depth};
    }

    [[nodiscard]] constexpr Extent3D fromVkExtent3D(const vk::Extent3D extent3D) noexcept {
        return Extent3D(extent3D.width, extent3D.height, extent3D.depth);
    }

    // Image aspect flags

    [[nodiscard]] constexpr vk::ImageAspectFlags toVkImageAspectFlags(const Format format) noexcept {
        switch (format) {
            case Format::D16_Unorm:
            case Format::D32_Sfloat:
                return vk::ImageAspectFlagBits::eDepth;

            case Format::D16_Unorm_S8_Uint:
            case Format::D24_Unorm_S8_Uint:
            case Format::D32_Sfloat_S8_Uint:
                return vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;

            case Format::Undefined:
            case Format::Count:
                return {};

            default:
                return vk::ImageAspectFlagBits::eColor;
        }
    }

    // Image usage flags

    [[nodiscard]] constexpr vk::ImageUsageFlags toVkImageUsageFlags(const ResourceUsage usage) noexcept {
        using U = vk::ImageUsageFlagBits;

        switch (usage) {
            case ResourceUsage::TransferSrc:       return U::eTransferSrc;
            case ResourceUsage::TransferDst:       return U::eTransferDst;

            case ResourceUsage::SampledRead:       return U::eSampled;

            case ResourceUsage::StorageRead:
            case ResourceUsage::StorageWrite:
            case ResourceUsage::StorageReadWrite:  return U::eStorage;

            case ResourceUsage::ColorAttachment:   return U::eColorAttachment;

            case ResourceUsage::DepthAttachment:
            case ResourceUsage::DepthReadOnly:     return U::eDepthStencilAttachment;

            default:                               return U{};
        }
    }

    // Image state

    [[nodiscard]] constexpr VulkanImageState stateForUsage(
        const ResourceUsage usage, const vk::PipelineStageFlags2 shaderStages
    ) noexcept {
        using Usage  = ResourceUsage;
        using Layout = vk::ImageLayout;
        using Stage  = vk::PipelineStageFlagBits2;
        using Access = vk::AccessFlagBits2;

        switch (usage) {
            case Usage::TransferSrc:
                return {Layout::eTransferSrcOptimal, Stage::eAllTransfer, Access::eTransferRead};

            case Usage::TransferDst:
                return {Layout::eTransferDstOptimal, Stage::eAllTransfer, Access::eTransferWrite};

            case Usage::SampledRead:
                return {Layout::eShaderReadOnlyOptimal, shaderStages, Access::eShaderSampledRead};

            case Usage::StorageRead:
                return {Layout::eGeneral, shaderStages, Access::eShaderStorageRead};

            case Usage::StorageWrite:
                return {Layout::eGeneral, shaderStages, Access::eShaderStorageWrite};

            case Usage::StorageReadWrite:
                return {Layout::eGeneral, shaderStages, Access::eShaderStorageRead | Access::eShaderStorageWrite};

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

            case Usage::Present:
                return {Layout::ePresentSrcKHR, Stage::eAllCommands, {}};

            default:
                return {};
        }
    }

    // Buffer stage flags

    [[nodiscard]] constexpr vk::BufferUsageFlags toVkBufferUsageFlags(const ResourceUsage usage) noexcept {
        using U = vk::BufferUsageFlagBits;

        switch (usage) {
            case ResourceUsage::TransferSrc:       return U::eTransferSrc;
            case ResourceUsage::TransferDst:       return U::eTransferDst;

            case ResourceUsage::UniformRead:       return U::eUniformBuffer;

            case ResourceUsage::StorageRead:
            case ResourceUsage::StorageWrite:
            case ResourceUsage::StorageReadWrite:  return U::eStorageBuffer;

            case ResourceUsage::IndirectRead:      return U::eIndirectBuffer;

            default:                               return U{};
        }
    }

    // Shader stage flags

    [[nodiscard]] constexpr vk::ShaderStageFlagBits toVkShaderStageFlagBits(const ShaderStage stage) noexcept {

        switch (stage) {
            case ShaderStage::Vertex:                 return vk::ShaderStageFlagBits::eVertex;
            case ShaderStage::TessellationControl:    return vk::ShaderStageFlagBits::eTessellationControl;
            case ShaderStage::TessellationEvaluation: return vk::ShaderStageFlagBits::eTessellationEvaluation;
            case ShaderStage::Geometry:               return vk::ShaderStageFlagBits::eGeometry;
            case ShaderStage::Fragment:               return vk::ShaderStageFlagBits::eFragment;
            case ShaderStage::Compute:                return vk::ShaderStageFlagBits::eCompute;
            case ShaderStage::RayGeneration:          return vk::ShaderStageFlagBits::eRaygenKHR;
            case ShaderStage::Intersection:           return vk::ShaderStageFlagBits::eIntersectionKHR;
            case ShaderStage::AnyHit:                 return vk::ShaderStageFlagBits::eAnyHitKHR;
            case ShaderStage::ClosestHit:             return vk::ShaderStageFlagBits::eClosestHitKHR;
            case ShaderStage::Miss:                   return vk::ShaderStageFlagBits::eMissKHR;
            case ShaderStage::Callable:               return vk::ShaderStageFlagBits::eCallableKHR;
            case ShaderStage::Mesh:                   return vk::ShaderStageFlagBits::eMeshEXT;
            case ShaderStage::Task:                   return vk::ShaderStageFlagBits::eTaskEXT;
        }

        return vk::ShaderStageFlagBits::eAll;
    }

    // Attachments ops

    [[nodiscard]] constexpr vk::AttachmentLoadOp toVkAttachmentLoadOp(const AttachmentLoadOp op) noexcept {

        switch (op) {
            case AttachmentLoadOp::None:     return vk::AttachmentLoadOp::eNone;
            case AttachmentLoadOp::Load:     return vk::AttachmentLoadOp::eLoad;
            case AttachmentLoadOp::Clear:    return vk::AttachmentLoadOp::eClear;
            case AttachmentLoadOp::DontCare: return vk::AttachmentLoadOp::eDontCare;
        }

        return vk::AttachmentLoadOp::eDontCare;
    }

    [[nodiscard]] constexpr vk::AttachmentStoreOp toVkAttachmentStoreOp(const AttachmentStoreOp op) noexcept {

        switch (op) {
            case AttachmentStoreOp::None:     return vk::AttachmentStoreOp::eNone;
            case AttachmentStoreOp::Store:    return vk::AttachmentStoreOp::eStore;
            case AttachmentStoreOp::DontCare: return vk::AttachmentStoreOp::eDontCare;
        }

        return vk::AttachmentStoreOp::eDontCare;
    }

    // Clear value

    [[nodiscard]] constexpr vk::ClearColorValue toVkClearColorValue(const Color clearColor) noexcept {
        return vk::ClearColorValue{clearColor.r, clearColor.g, clearColor.b, clearColor.a};
    }

    [[nodiscard]] constexpr vk::ClearDepthStencilValue toVkClearDepthStencilValue(
        const ClearDepthStencil clearDepthStencil
    ) noexcept {
        return vk::ClearDepthStencilValue{clearDepthStencil.depth, clearDepthStencil.stencil};
    }

    [[nodiscard]] constexpr vk::ClearValue toVkClearValue(const ClearValue& clearValue) noexcept {
        return vk::ClearValue{}
        .setColor(toVkClearColorValue(clearValue.color))
        .setDepthStencil(toVkClearDepthStencilValue(clearValue.depthStencil));
    }

} // namespace Noble::VulkanTranslate
