#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/assets/images/Image.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanCommandManager.h"
#include "graphics/vulkan/core/memory/VulkanUploader.h"

#include "VulkanImage.h"

#include <mutex>
#include <unordered_map>

namespace Noble {

class VulkanImageManager {
public:
    // TODO: Eventually replace this with a function parameter
    // (fine for now since most images stored on the disk are RGBA8)
    static constexpr auto HARDCODED_IMAGE_FORMAT = vk::Format::eR8G8B8A8Unorm;

    VulkanImageManager()  = default;
    ~VulkanImageManager() = default;

    VulkanImageManager(const VulkanImageManager&)            = delete;
    VulkanImageManager& operator=(const VulkanImageManager&) = delete;

    VulkanImageManager(VulkanImageManager&&)            = delete;
    VulkanImageManager& operator=(VulkanImageManager&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice& device, const VulkanCommandManager& commandManager
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] Expected<void> loadImage(VulkanImage*& image, Image* imageData);

    [[nodiscard]] Expected<void> loadImages(const std::vector<Image*>& images);

    [[nodiscard]] VulkanImage* getImage(const std::string& path) const {
        const auto cachedImage = _imageCache.find(path);
        return cachedImage != _imageCache.end() ? cachedImage->second.get() : nullptr;
    }

private:
    static constexpr std::size_t STAGING_BUFFER_ALIGNMENT = 256ULL; // 256 bytes
    static constexpr std::size_t MAX_BATCH_SIZE           = 64ULL * 1024U * 1024U; // 64 MiB

    [[nodiscard]] static std::uint32_t getMipLevels(const vk::Extent3D extent) noexcept {
        return static_cast<std::uint32_t>(std::floor(std::log2(std::max({extent.width, extent.height, extent.depth})))) + 1;
    }

    const VulkanDevice* _device = nullptr;

    VulkanUploader _uploader{};

    std::mutex _mutex{};

    std::unordered_map<std::string, std::unique_ptr<VulkanImage>> _imageCache{};
};

} // namespace Noble
