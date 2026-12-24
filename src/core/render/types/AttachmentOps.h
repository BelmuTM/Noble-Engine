#pragma once

#include "core/render/types/ClearValue.h"

#include <cstdint>

namespace Noble {

enum class AttachmentLoadOp : std::int8_t {
    None,
    Load,
    Clear,
    DontCare
};

enum class AttachmentStoreOp : std::int8_t {
    None,
    Store,
    DontCare
};

struct AttachmentOps {
    AttachmentLoadOp  loadOp  = AttachmentLoadOp::Clear;
    AttachmentStoreOp storeOp = AttachmentStoreOp::Store;

    ClearValue clearValue{};
};

} // namespace Noble
