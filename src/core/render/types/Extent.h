#pragma once

#include <cstdint>

namespace Noble {

struct Extent2D {
    std::uint32_t width  = 1;
    std::uint32_t height = 1;
};

struct Extent3D {
    std::uint32_t width  = 1;
    std::uint32_t height = 1;
    std::uint32_t depth  = 1;
};

}
