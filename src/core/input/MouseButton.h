#pragma once

#include <cstdint>

namespace Noble {

enum class MouseButton : std::uint8_t {
    Unknown = 0,

    Left,
    Right,
    Middle,

    Count
};

} // namespace Noble
