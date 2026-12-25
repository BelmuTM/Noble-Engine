#pragma once

#include "core/engine/DebugState.h"
#include "core/render/types/Extent.h"

#include <chrono>

namespace Noble {

struct alignas(16) FrameUniforms {
    float         frameTimeCounter = 0.0f;
    std::uint32_t frameCounter     = 0;

    Extent2D extent{};

    int debugMode = 0;

    void update(const Extent2D framebufferExtent, const DebugState& debugState) {

        static auto startTime   = std::chrono::high_resolution_clock::now();
        const  auto currentTime = std::chrono::high_resolution_clock::now();

        frameTimeCounter = std::chrono::duration<float>(currentTime - startTime).count();

        ++frameCounter;

        extent = framebufferExtent;

        debugMode = debugState.debugMode;
    }
};

} // namespace Noble
