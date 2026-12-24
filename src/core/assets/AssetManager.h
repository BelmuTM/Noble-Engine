#pragma once

#include "core/assets/images/ImageManager.h"
#include "core/assets/models/ModelManager.h"

#include "core/multithreading/ThreadPool.h"

#include <string>

namespace Noble {

class AssetManager {
public:
    static constexpr bool MIPMAPS_ENABLED = true;

    using ModelsMap   = std::unordered_map<std::string, ModelManager::ResourceHandlePointer>;
    using TexturesMap = std::unordered_map<std::string, ImageManager::ResourceHandlePointer>;

    AssetManager()  = default;
    ~AssetManager() = default;

    AssetManager(const AssetManager&)            = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    AssetManager(AssetManager&&)            = delete;
    AssetManager& operator=(AssetManager&&) = delete;

    void loadModelsAsync(ThreadPool& threadPool, const std::vector<std::string>& modelPaths);

    void loadTexturesAsync(ThreadPool& threadPool, const std::vector<std::string>& texturePaths);

    [[nodiscard]]       ModelManager& getModelManager()       noexcept { return _modelManager; }
    [[nodiscard]] const ModelManager& getModelManager() const noexcept { return _modelManager; }

    [[nodiscard]]       ImageManager& getImageManager()       noexcept { return _imageManager; }
    [[nodiscard]] const ImageManager& getImageManager() const noexcept { return _imageManager; }

    [[nodiscard]]       ModelsMap& getModels()       noexcept { return _models; }
    [[nodiscard]] const ModelsMap& getModels() const noexcept { return _models; }

    [[nodiscard]]       TexturesMap& getTextures()       noexcept { return _textures; }
    [[nodiscard]] const TexturesMap& getTextures() const noexcept { return _textures; }

private:
    ModelManager _modelManager{};
    ImageManager _imageManager{};

    ModelsMap   _models{};
    TexturesMap _textures{};
};

} // namespace Noble
