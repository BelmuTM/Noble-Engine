#pragma once

#include <cstdint>

namespace Noble {

enum class Format : std::uint8_t {
    Undefined = 0,

    // 8-bit normalized
    R8_Unorm,
    RG8_Unorm,
    RGB8_Unorm,
    RGBA8_Unorm,
    BGRA8_Unorm,

    // 8-bit sRGB
    R8_Srgb,
    RG8_Srgb,
    RGB8_Srgb,
    RGBA8_Srgb,
    BGRA8_Srgb,

    // 16-bit float
    R16_Sfloat,
    RG16_Sfloat,
    RGB16_Sfloat,
    RGBA16_Sfloat,

    // 32-bit float
    R32_Sfloat,
    RG32_Sfloat,
    RGB32_Sfloat,
    RGBA32_Sfloat,

    // Depth (+ Stencil)
    D16_Unorm,
    D32_Sfloat,
    D16_Unorm_S8_Uint,
    D24_Unorm_S8_Uint,
    D32_Sfloat_S8_Uint,

    Count
};

} // namespace Noble
