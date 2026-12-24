#pragma once

#include <cstdint>

namespace Noble {

using VulkanMaterialId = std::uint32_t;

static constexpr VulkanMaterialId INVALID_MATERIAL_ID = ~0u;

} // namespace Noble
