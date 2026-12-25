#pragma once

#include "core/platform/GraphicsAPI.h"

#include <cstdint>
#include <string>

namespace Noble {

struct WindowCreateInfo {
    std::uint32_t width  = 0;
    std::uint32_t height = 0;

    std::string title = "Undefined_Window";

    GraphicsAPI graphicsAPI = GraphicsAPI::Vulkan;
};

} // namespace Noble
