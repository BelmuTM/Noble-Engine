#pragma once

#include "core/render/types/AttachmentOps.h"
#include "core/render/types/ResourceUsage.h"

#include "core/render/graph/GraphResource.h"

#include <optional>

namespace Noble {

struct PassResourceUse {
    GraphResourceId resourceId = 0;

    ResourceUsage usage = ResourceUsage::ColorAttachment;

    std::optional<AttachmentOps> attachment;
};

} // namespace Noble
