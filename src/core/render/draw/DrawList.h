#pragma once

#include "DrawFlags.h"

namespace Noble {

enum class CullMode : std::uint8_t {
    None,
    Frustum
};

struct DrawListInfo {
    DrawFlags drawFlags{};

    CullMode cullMode = CullMode::None;

    bool operator==(const DrawListInfo&) const = default;
};

using DrawListId = std::uint32_t;

} // namespace Noble
