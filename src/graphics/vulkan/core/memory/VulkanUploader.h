#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/core/VulkanDevice.h"
#include "graphics/vulkan/core/VulkanCommandManager.h"

#include "graphics/vulkan/resources/buffers/VulkanBuffer.h"

namespace Noble {

class VulkanUploader {
public:
    using RecordFunction = std::function<Expected<void>(vk::CommandBuffer, const VulkanBuffer&, vk::DeviceSize)>;

    VulkanUploader()  = default;
    ~VulkanUploader() = default;

    VulkanUploader(const VulkanUploader&)            = delete;
    VulkanUploader& operator=(const VulkanUploader&) = delete;

    VulkanUploader(VulkanUploader&&)            = delete;
    VulkanUploader& operator=(VulkanUploader&&) = delete;

    [[nodiscard]] Expected<void> create(
        const VulkanDevice&         device,
        const VulkanCommandManager& commandManager,
        vk::DeviceSize              capacity = 64ULL * 1024U * 1024U // 64 MiB
    ) noexcept;

    void destroy() noexcept;

    [[nodiscard]] Expected<void> upload(
        const void*           data,
        vk::DeviceSize        size,
        vk::DeviceSize        alignment,
        const RecordFunction& record
    );

    [[nodiscard]] Expected<void> uploadBuffer(
        const VulkanBuffer& dstBuffer,
        vk::DeviceSize      dstOffset,
        const void*         data,
        vk::DeviceSize      size
    );

    [[nodiscard]] Expected<void> flush();

private:
    [[nodiscard]] Expected<void> uploadDedicated(
        const void*           data,
        vk::DeviceSize        size,
        const RecordFunction& record
    );

    const VulkanDevice*         _device         = nullptr;
    const VulkanCommandManager* _commandManager = nullptr;

    VulkanBuffer _stagingBuffer{};

    vk::DeviceSize _capacity = 0;
    vk::DeviceSize _offset   = 0;

    vk::CommandBuffer _commandBuffer{};
};

} // namespace Noble
