#pragma once

#include "Image.h"

#include "core/debug/ErrorHandling.h"
#include "core/assets/AsyncResourceManager.h"

#include <string>

namespace Noble {

class ImageManager : public AsyncResourceManager<Image> {
public:
    ImageManager()  = default;
    ~ImageManager() = default;

    ImageManager(const ImageManager&)            = delete;
    ImageManager& operator=(const ImageManager&) = delete;

    ImageManager(ImageManager&&)            = delete;
    ImageManager& operator=(ImageManager&&) = delete;

    ResourceHandlePointer load(const std::string& path, bool hasMipmaps = false);

    Expected<const Image*> loadBlocking(const std::string& path, bool hasMipmaps = false);
};

} // namespace Noble
