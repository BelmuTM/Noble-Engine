#pragma once

#include <glm/glm.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <memory>
#include <string>

namespace Noble {

struct Image {
    std::string path;

    struct PixelDeleter {
        void operator()(std::uint8_t* p) const noexcept { std::free(p); }
    };
    std::unique_ptr<std::uint8_t[], PixelDeleter> pixels{};

    int width    = 0;
    int height   = 0;
    int channels = 0;

    std::size_t byteSize = 0;

    bool hasMipmaps = false; // TODO: Move this to a Texture class

    [[nodiscard]] bool isValid() const noexcept {
        return pixels != nullptr
            && width > 0
            && height > 0
            && channels > 0
            && byteSize > 0;
    }

    static std::uint8_t toByte(const float value) {
        return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f);
    }

    static Image createSinglePixelImage(const glm::vec3& color) {
        Image image{};

        image.path = std::format("{}_{}_{}_image", color.r, color.g, color.b);

        image.pixels.reset(static_cast<std::uint8_t*>(std::malloc(4)));
        image.pixels[0] = toByte(color.r);
        image.pixels[1] = toByte(color.g);
        image.pixels[2] = toByte(color.b);
        image.pixels[3] = 0xFF;

        image.width      = 1;
        image.height     = 1;
        image.channels   = 4;
        image.byteSize   = 4;
        image.hasMipmaps = false;

        return image;
    }
};

} // namespace Noble
