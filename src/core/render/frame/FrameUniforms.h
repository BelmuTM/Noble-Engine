#pragma once

#include "core/engine/DebugState.h"

#include <chrono>

namespace Noble {

struct alignas(16) FrameUniforms {
    float frameTimeCounter;
    float frameCounter;

    float viewWidth;
    float viewHeight;

    int debugMode = 0;

    void update(const std::uint32_t width, const std::uint32_t height, const DebugState& debugState) {

        static auto startTime   = std::chrono::high_resolution_clock::now();
        const  auto currentTime = std::chrono::high_resolution_clock::now();

        frameTimeCounter = std::chrono::duration<float>(currentTime - startTime).count();

        ++frameCounter;

        viewWidth  = static_cast<float>(width);
        viewHeight = static_cast<float>(height);

        debugMode = debugState.debugMode;
    }
};

}
