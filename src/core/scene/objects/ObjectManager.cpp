#include "ObjectManager.h"

#include "debug/Logger.h"
#include "debug/ScopedTimer.h"

#include "core/multithreading/ThreadPool.h"

#include "core/assets/AssetPaths.h"

#include <memory>
#include <ranges>

namespace Noble {

namespace {
    constexpr Logger::Channel logger{"ObjectManager"};
}

void ObjectManager::addObject(
    const std::string& modelPath,
    const glm::vec3    position,
    const glm::vec3    rotation,
    const glm::vec3    scale
) {
    _objectDescriptors.emplace_back(AssetPaths::MODELS + modelPath, position, rotation, scale);
}

void ObjectManager::addScene(const Scene& scene) {

    for (const auto& [modelPath, position, rotation, scale] : scene.getObjects()) {
        addObject(modelPath, position, rotation, scale);
    }
}

void ObjectManager::createObjects() {

    // Multithreaded objects loading (models, textures) using a thread pool
    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 4; // Fail-safe

    ThreadPool threadPool{numThreads};

    // Load models
    _modelPaths.clear();

    for (const auto& objectDescriptor : _objectDescriptors) {
        _modelPaths.push_back(objectDescriptor.modelPath);
    }

    ScopedTimer assetTimer([](const std::string& name, auto duration) {
        logger.info("{} took {} ms", name, duration.count());
    });

    assetTimer.start("Loading models");

    _assetManager.loadModelsAsync(threadPool, _modelPaths);

    assetTimer.stop();

    // Load textures
    _texturePaths.clear();

    for (const auto& model : _assetManager.getModels() | std::views::values) {

        if (model->resource->texturePaths.empty()) continue;

        for (const auto& texturePath : model->resource->texturePaths) {
            if (!texturePath.empty()) {
                _texturePaths.push_back(texturePath);
            }
        }
    }

    assetTimer.start("Loading textures");

    _assetManager.loadTexturesAsync(threadPool, _texturePaths);

    assetTimer.stop();

    // Create objects
    std::vector<std::future<std::unique_ptr<Object>>> objectFutures;

    for (const auto& [modelPath, position, rotation, scale] : _objectDescriptors) {

        const Model* model = _assetManager.getModelManager().get(modelPath);

        if (!model) {
            logger.error("Failed to create object: model not ready \"{}\".", modelPath);
            continue;
        }

        auto object = std::make_unique<Object>();
        object->create(model, position, rotation, scale);
        _objects.push_back(std::move(object));
    }

    for (auto& objectFuture : objectFutures) {
        if (objectFuture.valid()) {
            if (auto object = objectFuture.get())
                _objects.push_back(std::move(object));
        }
    }
}

} // namespace Noble
