#pragma once

#include "core/render/DrawFlags.h"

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
