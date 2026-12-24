#pragma once

#include "core/render/types/Color.h"

#include <cstdint>

namespace Noble {

struct ClearDepthStencil {
    float         depth   = 0.0f;
    std::uint32_t stencil = 0;
};

struct ClearValue {
    Color             color = {0.0f, 0.0f, 0.0f, 1.0f};
    ClearDepthStencil depthStencil{};
};

} // namespace Noble
