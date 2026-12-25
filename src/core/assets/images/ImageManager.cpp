#include "ImageManager.h"

#include "debug/Logger.h"

#include "libraries/stbUsage.h"

namespace Noble {

namespace {
    constexpr Logger::Channel logger{"ImageManager"};
}

// TODO: Implement asset tracking (metadata: timestamp, path, etc...)

ImageManager::ResourceHandlePointer ImageManager::load(const std::string& path, const bool hasMipmaps) {

    return loadAsync(path, [path, hasMipmaps]() -> Expected<ResourcePointer> {

        logger.info("Loading image \"{}\"", path);

        // Load image bytes
        int width, height, channels;
        stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);

        if (!pixels) {
            return NB_FAIL("ImageManager", "Failed to load image \"{}\": {}", path, stbi_failure_reason());
        }

        const std::size_t byteSize = width * height * STBI_rgb_alpha;

        auto image = std::make_unique<Image>();

        image->path       = path;
        image->pixels.reset(pixels);
        image->width      = width;
        image->height     = height;
        image->channels   = STBI_rgb_alpha;
        image->byteSize   = byteSize;
        image->hasMipmaps = hasMipmaps;

        return Expected(std::move(image));
    });
}

Expected<const Image*> ImageManager::loadBlocking(const std::string& path, const bool hasMipmaps) {

    const ResourceHandlePointer handle = load(path, hasMipmaps);

    if (!handle) {
        return NB_FAIL("ImageManager", "Failed to initiate load for image \"{}\".", path);
    }

    // WARNING: Spin-wait, only acceptable at startup, do not use in engine loop
    while (handle->isPending()) { std::this_thread::yield(); }

    if (handle->isFailed()) {
        return Unexpected(handle->failure);
    }

    return Expected<const Image*>(handle->resource.get());
}

} // namespace Noble
