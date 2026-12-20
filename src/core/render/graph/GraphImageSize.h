#pragma once

#include "core/render/types/Extent.h"

#include <algorithm>
#include <cstdint>

namespace Noble {

struct GraphImageSize {
    enum class Mode : std::uint8_t { ScreenRelative, Absolute };

    Mode     mode         = Mode::ScreenRelative;
    float    scale        = 1.0f;
    Extent3D absoluteSize = {.width = 1, .height = 1, .depth = 1};

    [[nodiscard]] Extent3D resolve(const Extent2D screenExtent) const {

        if (mode == Mode::Absolute) return absoluteSize;

        return Extent3D{
            .width  = std::max(1u, static_cast<std::uint32_t>(static_cast<float>(screenExtent.width) * scale)),
            .height = std::max(1u, static_cast<std::uint32_t>(static_cast<float>(screenExtent.height) * scale)),
            .depth  = 1u
        };
    }
};

}
