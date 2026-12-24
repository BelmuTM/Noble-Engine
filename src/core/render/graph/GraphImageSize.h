#pragma once

#include "core/render/types/Extent.h"

#include <algorithm>
#include <cstdint>

namespace Noble {

struct GraphImageSize {
    enum class Mode : std::uint8_t { ScreenRelative, Absolute };

    Mode     mode         = Mode::ScreenRelative;
    float    scale        = 1.0f;
    Extent3D absoluteSize = Extent3D(1, 1, 1);

    [[nodiscard]] constexpr Extent3D resolve(const Extent2D screenExtent) const {

        if (mode == Mode::Absolute) return absoluteSize;

        return Extent3D(
            std::max(1u, static_cast<std::uint32_t>(static_cast<float>(screenExtent.width) * scale)),
            std::max(1u, static_cast<std::uint32_t>(static_cast<float>(screenExtent.height) * scale)),
            1u
        );
    }
};

} // namespace Noble
