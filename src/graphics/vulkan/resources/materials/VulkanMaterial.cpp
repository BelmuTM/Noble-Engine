#include "VulkanMaterial.h"

#include "debug/Logger.h"

namespace Noble {

namespace {
    constexpr Logger::Channel logger{"VulkanMaterial"};
}

Expected<void> VulkanMaterial::create(const Material& sourceMaterial, VulkanImageManager* imageManager) {
    _sourceMaterial = sourceMaterial;

    // Load all textures
    NB_TRY(loadTextures(imageManager));

    return {};
}

Expected<void> VulkanMaterial::loadTexture(
    VulkanImageManager* imageManager,
    const TextureType   type,
    const std::string&  path,
    const glm::vec3&    fallbackColor
) {
    VulkanImage* texturePtr = path.empty()
        ? nullptr
        : imageManager->getImage(path);

    // Load a single pixel image with the fallback color if the texture wasn't properly loaded
    if (!texturePtr) {
        Image fallbackColorImage = Image::createSinglePixelImage(fallbackColor);
        NB_TRY(imageManager->loadImage(texturePtr, &fallbackColorImage));
    }

    if (!texturePtr && !path.empty()) {
        logger.warning("Failed to load texture: image not found in cache \"{}\".", path);
    }

    setTexture(type, texturePtr);

    return {};
}

Expected<void> VulkanMaterial::loadTextures(VulkanImageManager* imageManager) {
    NB_TRY(loadTexture(imageManager, TextureType::Albedo, _sourceMaterial.albedoPath, _sourceMaterial.diffuse));
    NB_TRY(loadTexture(imageManager, TextureType::Normal, _sourceMaterial.normalPath, _sourceMaterial.normal));
    NB_TRY(loadTexture(imageManager, TextureType::Specular, _sourceMaterial.specularPath, _sourceMaterial.specular));
    return {};
}

} // namespace Noble
