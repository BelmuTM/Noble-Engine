#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/assets/shaders/ShaderAsset.h"

namespace Noble {

class IShaderCompiler {
public:
    virtual ~IShaderCompiler() = default;

    [[nodiscard]] virtual Expected<ShaderBinary> compile(const std::string& path) const = 0;
};

} // namespace Noble
