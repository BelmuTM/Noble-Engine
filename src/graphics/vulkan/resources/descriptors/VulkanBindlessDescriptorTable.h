#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "VulkanDescriptorManager.h"
#include "VulkanDescriptorSets.h"

#include "graphics/vulkan/resources/samplers/VulkanSamplerManager.h"

#include <array>

namespace Noble {

using VulkanBindlessDescriptorIndex = std::uint32_t;

static constexpr VulkanBindlessDescriptorIndex INVALID_DESCRIPTOR_ID = ~0u;

enum class VulkanBindlessDescriptorBinding : std::uint8_t {
    Sampler      = 0,
    SampledImage = 1,
    StorageImage = 2,
    Count
};

class VulkanBindlessDescriptorTable {
public:
    static constexpr std::uint32_t BINDING_SAMPLERS       = 0;
    static constexpr std::uint32_t BINDING_SAMPLED_IMAGES = 1;
    static constexpr std::uint32_t BINDING_STORAGE_IMAGES = 2;

    static constexpr std::uint32_t MAX_SAMPLERS       = 2048;
    static constexpr std::uint32_t MAX_SAMPLED_IMAGES = 2048;
    static constexpr std::uint32_t MAX_STORAGE_IMAGES = 2048;

    VulkanBindlessDescriptorTable()  = default;
    ~VulkanBindlessDescriptorTable() = default;

    VulkanBindlessDescriptorTable(const VulkanBindlessDescriptorTable&)            = delete;
    VulkanBindlessDescriptorTable& operator=(const VulkanBindlessDescriptorTable&) = delete;

    VulkanBindlessDescriptorTable(VulkanBindlessDescriptorTable&&)            = delete;
    VulkanBindlessDescriptorTable& operator=(VulkanBindlessDescriptorTable&&) = delete;

    [[nodiscard]] Expected<void> create(const vk::Device& device) noexcept;

    void destroy() noexcept;

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> allocate(VulkanBindlessDescriptorBinding binding);

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> getOrCreateSampledImage(const VulkanImage* image);
    // [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> getOrCreateStorageImage(const VulkanImage* image);

    void update(
        VulkanBindlessDescriptorBinding binding,
        VulkanBindlessDescriptorIndex   index,
        VulkanDescriptorInfo            info
    ) const;

    void updateSampledImage(const VulkanImage* image, vk::ImageLayout layout) const;
    // void updateStorageImage(const VulkanImage* image) const;

    [[nodiscard]] Expected<void> syncSamplerDescriptors(const VulkanSamplerManager& samplerManager);

    [[nodiscard]] static VulkanDescriptorScheme getDescriptorScheme() noexcept {

        constexpr auto flags = vk::DescriptorBindingFlagBits::ePartiallyBound
                             | vk::DescriptorBindingFlagBits::eUpdateAfterBind
                             | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;

        return VulkanDescriptorScheme{
            {BINDING_SAMPLERS      , vk::DescriptorType::eSampler,      vk::ShaderStageFlagBits::eAll, MAX_SAMPLERS,       flags},
            {BINDING_SAMPLED_IMAGES, vk::DescriptorType::eSampledImage, vk::ShaderStageFlagBits::eAll, MAX_SAMPLED_IMAGES, flags},
            {BINDING_STORAGE_IMAGES, vk::DescriptorType::eStorageImage, vk::ShaderStageFlagBits::eAll, MAX_STORAGE_IMAGES, flags},
        };
    }

    [[nodiscard]] vk::DescriptorSetLayout getLayout() const noexcept { return _descriptorManager.getLayout(); }
    [[nodiscard]] vk::DescriptorSet       getSet()    const noexcept { return _descriptorSet->getSet(0); }

private:
    void updateSampledImage(
        VulkanBindlessDescriptorIndex index,
        const VulkanImage*            image,
        vk::ImageLayout               layout
    ) const;

    static constexpr std::size_t BINDING_COUNT = static_cast<std::size_t>(VulkanBindlessDescriptorBinding::Count);

    static constexpr std::array<std::uint32_t, BINDING_COUNT> CAPACITIES{
        MAX_SAMPLERS, MAX_SAMPLED_IMAGES, MAX_STORAGE_IMAGES
    };

    static constexpr std::array<vk::DescriptorType, BINDING_COUNT> TYPES{
        vk::DescriptorType::eSampler, vk::DescriptorType::eSampledImage, vk::DescriptorType::eStorageImage
    };

    VulkanDescriptorManager _descriptorManager{};

    const VulkanDescriptorSets* _descriptorSet = nullptr;

    std::array<std::uint32_t, BINDING_COUNT> _nextIndex{};

    std::uint32_t _registeredSamplers = 0;

    std::unordered_map<const VulkanImage*, VulkanBindlessDescriptorIndex> _sampledImageDescriptorIndices{};
    std::unordered_map<const VulkanImage*, VulkanBindlessDescriptorIndex> _storageImageDescriptorIndices{};
};

}
