#pragma once

#include <cstdint>

namespace Noble {

enum class Key : std::uint8_t {
    Unknown = 0,

    W,
    A,
    S,
    D,
    Q,
    E,
    Space,
    Tab,
    LeftShift,
    LeftControl,

    Count
};

} // namespace Noble
