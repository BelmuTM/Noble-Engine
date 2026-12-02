#pragma once

#include "graphics/vulkan/common/VulkanHeader.h"

#include "graphics/vulkan/resources/images/VulkanImage.h"
#include "graphics/vulkan/resources/ssbo/VulkanStorageBuffer.h"
#include "graphics/vulkan/resources/ubo/VulkanUniformBuffer.h"

struct VulkanDescriptorInfo {
    vk::DescriptorType       type;
    vk::DescriptorImageInfo  imageInfo{};
    vk::DescriptorBufferInfo bufferInfo{};
    std::uint32_t            binding;
    std::uint32_t            arrayElement = 0;

    [[nodiscard]] static VulkanDescriptorInfo makeCombinedImageSamplerInfo(
        const VulkanImage& image, vk::ImageLayout imageLayout, vk::Sampler sampler, const std::uint32_t _binding
    ) {
        return VulkanDescriptorInfo {
            .type      = vk::DescriptorType::eCombinedImageSampler,
            .imageInfo = {sampler, image.getImageView(), imageLayout},
            .binding   = _binding
        };
    }

    [[nodiscard]] static VulkanDescriptorInfo makeSamplerInfo(
        vk::Sampler sampler, const std::uint32_t _binding
    ) {
        return VulkanDescriptorInfo {
            .type      = vk::DescriptorType::eSampler,
            .imageInfo = {sampler, vk::ImageView{}, vk::ImageLayout{}},
            .binding   = _binding
        };
    }

    [[nodiscard]] static VulkanDescriptorInfo makeSampledImageInfo(
        const VulkanImage& image, vk::ImageLayout imageLayout, const std::uint32_t _binding
    ) {
        return VulkanDescriptorInfo {
            .type      = vk::DescriptorType::eSampledImage,
            .imageInfo = {vk::Sampler{}, image.getImageView(), imageLayout},
            .binding   = _binding
        };
    }

    [[nodiscard]] static VulkanDescriptorInfo makeStorageImageInfo(
        const VulkanImage& image, const std::uint32_t _binding
    ) {
        return VulkanDescriptorInfo {
            .type      = vk::DescriptorType::eStorageImage,
            .imageInfo = {vk::Sampler{}, image.getImageView(), vk::ImageLayout::eGeneral},
            .binding   = _binding
        };
    }

    [[nodiscard]] static VulkanDescriptorInfo makeUniformBufferInfo(
        const VulkanUniformBuffer& uniformBuffer, const std::uint32_t _binding, const std::uint32_t frameIndex
    ) {
        return VulkanDescriptorInfo {
            .type       = vk::DescriptorType::eUniformBuffer,
            .bufferInfo = {uniformBuffer.getBuffer(frameIndex).handle(), 0, uniformBuffer.getBufferSize()},
            .binding    = _binding
        };
    }

    [[nodiscard]] static VulkanDescriptorInfo makeStorageBufferInfo(
        const VulkanStorageBuffer& storageBuffer, const std::uint32_t _binding, const std::uint32_t frameIndex
    ) {
        return VulkanDescriptorInfo {
            .type       = vk::DescriptorType::eStorageBuffer,
            .bufferInfo = {storageBuffer.getBuffer(frameIndex).handle(), 0, storageBuffer.getBufferSize()},
            .binding    = _binding
        };
    }

};
