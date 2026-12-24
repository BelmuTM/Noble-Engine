#pragma once

#include <cstdint>

namespace Noble {

struct VulkanInstanceHandle {
    std::uint32_t objectIndex;
    std::uint32_t materialIndex;
};

} // namespace Noble
