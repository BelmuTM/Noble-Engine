#pragma once

#include <cstdint>

namespace Noble {

enum class ResourceUsage : std::uint8_t {
    Undefined = 0,

    ColorAttachment,
    DepthAttachment,
    DepthReadOnly,
    SampledRead,
    StorageRead,
    StorageWrite,
    StorageReadWrite,
    TransferSrc,
    TransferDst,
    IndirectRead,
    UniformRead,
    Present
};

namespace Usage {
    [[nodiscard]] constexpr bool isAttachmentUsage(const ResourceUsage u) noexcept {
        return u == ResourceUsage::ColorAttachment
            || u == ResourceUsage::DepthAttachment
            || u == ResourceUsage::DepthReadOnly;
    }

    [[nodiscard]] constexpr bool isDepthUsage(const ResourceUsage u) noexcept {
        return u == ResourceUsage::DepthAttachment
            || u == ResourceUsage::DepthReadOnly;
    }

    [[nodiscard]] constexpr bool isWriteUsage(const ResourceUsage u) noexcept {
        return u == ResourceUsage::ColorAttachment
            || u == ResourceUsage::DepthAttachment
            || u == ResourceUsage::StorageWrite
            || u == ResourceUsage::StorageReadWrite
            || u == ResourceUsage::TransferDst;
    }
}

} // namespace Noble
