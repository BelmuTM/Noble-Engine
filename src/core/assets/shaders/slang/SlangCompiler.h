#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/assets/AssetPaths.h"
#include "core/assets/shaders/IShaderCompiler.h"
#include "core/assets/shaders/ShaderAsset.h"

#include <slang.h>
#include <slang-com-ptr.h>

#include <string>

namespace Noble {

class SlangCompiler final : public IShaderCompiler {
public:
    SlangCompiler() = default;
    ~SlangCompiler() override;

    SlangCompiler(const SlangCompiler&)            = delete;
    SlangCompiler& operator=(const SlangCompiler&) = delete;

    SlangCompiler(SlangCompiler&&)            = delete;
    SlangCompiler& operator=(SlangCompiler&&) = delete;

    [[nodiscard]] Expected<void> create();

    [[nodiscard]] Expected<ShaderBinary> compile(const std::string& path) const override;

private:
    static constexpr const char* SEARCH_PATHS[] = {
        AssetPaths::SHADERS
    };

    [[nodiscard]] static Expected<ShaderStage> toShaderStage(const SlangStage stage) {
        switch (stage) {
            case SLANG_STAGE_VERTEX:         return Expected(ShaderStage::Vertex);
            case SLANG_STAGE_HULL:           return Expected(ShaderStage::TessellationControl);
            case SLANG_STAGE_DOMAIN:         return Expected(ShaderStage::TessellationEvaluation);
            case SLANG_STAGE_GEOMETRY:       return Expected(ShaderStage::Geometry);
            case SLANG_STAGE_FRAGMENT:       return Expected(ShaderStage::Fragment);
            case SLANG_STAGE_COMPUTE:        return Expected(ShaderStage::Compute);
            case SLANG_STAGE_RAY_GENERATION: return Expected(ShaderStage::RayGeneration);
            case SLANG_STAGE_INTERSECTION:   return Expected(ShaderStage::Intersection);
            case SLANG_STAGE_ANY_HIT:        return Expected(ShaderStage::AnyHit);
            case SLANG_STAGE_CLOSEST_HIT:    return Expected(ShaderStage::ClosestHit);
            case SLANG_STAGE_MISS:           return Expected(ShaderStage::Miss);
            case SLANG_STAGE_CALLABLE:       return Expected(ShaderStage::Callable);
            case SLANG_STAGE_MESH:           return Expected(ShaderStage::Mesh);
            case SLANG_STAGE_AMPLIFICATION:  return Expected(ShaderStage::Task);

            default:
                return NB_FAIL("ShaderStage", "Unsupported Slang shader stage.");
        }
    }

    Slang::ComPtr<slang::IGlobalSession> _globalSession{};

    Slang::ComPtr<slang::ISession> _session{};
};

} // namespace Noble
