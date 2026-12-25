#pragma once

#include <cstdint>

namespace Noble {

enum class GraphicsAPI : std::uint8_t {
    Vulkan,
    Direct3D12,
    Metal
};

} // namespace Noble
