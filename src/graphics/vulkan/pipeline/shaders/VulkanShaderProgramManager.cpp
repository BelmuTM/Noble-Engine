#include "VulkanShaderProgramManager.h"

#include "core/assets/AssetPaths.h"

#include <ranges>

namespace Noble {

Expected<void> VulkanShaderProgramManager::create(const vk::Device& device) noexcept {
    _device = device;

    NB_TRY(_slangCompiler.create());

    return {};
}

void VulkanShaderProgramManager::destroy() noexcept {

    for (const auto& shaderProgram : _programCache | std::views::values) {
        shaderProgram->destroy();
    }

    _device = VK_NULL_HANDLE;
}

Expected<const VulkanShaderProgram*> VulkanShaderProgramManager::load(const std::string& path) {
    {
        // Fast path: shader program already in cache
        std::lock_guard lock(_mutex);

        if (const auto cachedProgram = _programCache.find(path); cachedProgram != _programCache.end()) {
            const VulkanShaderProgram* cachedProgramPtr = cachedProgram->second.get();
            return Expected(cachedProgramPtr);
        }
    }

    const std::string fullPath = AssetPaths::SHADERS + path;

    // Compile binary
    ShaderBinary binary;
    NB_TRY_ASSIGN(binary, _slangCompiler.compile(fullPath));

    VulkanShaderProgram tempProgram{};

    NB_TRY(tempProgram.load(binary, _device));

    // Insert shader program into cache
    std::lock_guard lock(_mutex);

    auto [cachedProgram, inserted] =
        _programCache.try_emplace(path, std::make_unique<VulkanShaderProgram>(std::move(tempProgram)));

    const VulkanShaderProgram* cachedProgramPtr = cachedProgram->second.get();

    return Expected(cachedProgramPtr);
}

} // namespace Noble
