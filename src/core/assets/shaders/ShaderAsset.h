#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Noble {

enum class ShaderStage : std::uint8_t {
    Vertex,
    TessellationControl,
    TessellationEvaluation,
    Geometry,
    Fragment,
    Compute,
    RayGeneration,
    Intersection,
    AnyHit,
    ClosestHit,
    Miss,
    Callable,
    Mesh,
    Task
};

struct ShaderEntryPoint {
    std::string name = "main";
    ShaderStage stage;
    std::vector<std::uint32_t> bytecode{};
};

using ShaderBinary = std::vector<ShaderEntryPoint>;

} // namespace Noble
