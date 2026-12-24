#pragma once

#include <cstdint>

namespace Noble {

using GraphResourceId = std::uint32_t;

enum class GraphResourceType : std::uint8_t {
    Transient,
    External,
    Presentation
};

} // namespace Noble
