#pragma once

#include <cstdint>

namespace Noble {

struct Extent2D {
    std::uint32_t width  = 1;
    std::uint32_t height = 1;

    constexpr Extent2D() = default;

    constexpr explicit Extent2D(
        const std::uint32_t width,
        const std::uint32_t height = 1
    ) : width(width), height(height) {}
};

struct Extent3D {
    std::uint32_t width  = 1;
    std::uint32_t height = 1;
    std::uint32_t depth  = 1;

    constexpr Extent3D() = default;

    constexpr explicit Extent3D(
        const std::uint32_t width,
        const std::uint32_t height = 1,
        const std::uint32_t depth  = 1
    ) : width(width), height(height), depth(depth) {}

    constexpr explicit Extent3D(
        const Extent2D      extent,
        const std::uint32_t depth = 1
    ) : Extent3D(extent.width, extent.height, depth) {}
};

} // namespace Noble
