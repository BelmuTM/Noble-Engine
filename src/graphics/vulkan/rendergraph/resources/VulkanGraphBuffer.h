#pragma once

#include "core/render/graph/GraphBufferInfo.h"

#include "graphics/vulkan/resources/buffers/VulkanBuffer.h"

#include <functional>

namespace Noble {

struct VulkanGraphBuffer {
    GraphBufferInfo info{};

    vk::BufferUsageFlags usageFlags{};

    VulkanBuffer* buffer = nullptr;

    std::function<VulkanBuffer*()> bufferResolver;

    explicit VulkanGraphBuffer(GraphBufferInfo _info) : info(std::move(_info)) {}

    [[nodiscard]] VulkanBuffer* resolveBuffer() const {
        if (buffer || !bufferResolver) return buffer;
        return bufferResolver();
    }

    VulkanGraphBuffer& setBuffer(VulkanBuffer* _buffer) noexcept { buffer = _buffer; return *this; }

    VulkanGraphBuffer& setBufferResolver(std::function<VulkanBuffer*()> _bufferResolver) noexcept {
        bufferResolver = std::move(_bufferResolver);
        return *this;
    }
};

} // namespace Noble
