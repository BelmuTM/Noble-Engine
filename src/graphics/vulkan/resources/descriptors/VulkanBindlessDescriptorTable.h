#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "VulkanDescriptorManager.h"
#include "VulkanDescriptorSets.h"

#include "graphics/vulkan/resources/samplers/VulkanSamplerManager.h"

#include <array>
#include <vector>

namespace Noble {

using VulkanBindlessHandle = std::uint32_t;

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

    [[nodiscard]] VulkanBindlessHandle createHandle() noexcept {
        _slots.push_back(EMPTY_SLOTS);
        return static_cast<VulkanBindlessHandle>(_slots.size() - 1);
    }

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> allocate(VulkanBindlessDescriptorBinding binding);

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> acquire(
        VulkanBindlessHandle            handle,
        VulkanBindlessDescriptorBinding binding
    );

    [[nodiscard]] Expected<VulkanBindlessDescriptorIndex> bind(
        VulkanBindlessHandle            handle,
        VulkanBindlessDescriptorBinding binding,
        const VulkanDescriptorInfo&     info
    );

    void update(
        VulkanBindlessDescriptorBinding binding,
        VulkanBindlessDescriptorIndex   descriptorIndex,
        VulkanDescriptorInfo            info
    ) const;

    [[nodiscard]] Expected<void> syncSamplerDescriptors(const VulkanSamplerManager& samplerManager);

    [[nodiscard]] static VulkanDescriptorScheme getDescriptorScheme() noexcept {
        return VulkanDescriptorScheme{DESCRIPTOR_SCHEME.begin(), DESCRIPTOR_SCHEME.end()};
    }

    [[nodiscard]] vk::DescriptorSetLayout getLayout() const noexcept { return _descriptorManager.getLayout(); }
    [[nodiscard]] vk::DescriptorSet       getSet()    const noexcept { return _descriptorSet->getSet(0); }

private:
    static constexpr std::size_t BINDING_COUNT = static_cast<std::size_t>(VulkanBindlessDescriptorBinding::Count);

    static constexpr auto DESCRIPTOR_BINDING_FLAGS = vk::DescriptorBindingFlagBits::ePartiallyBound
                                                   | vk::DescriptorBindingFlagBits::eUpdateAfterBind
                                                   | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;

    static constexpr std::array<VulkanDescriptorBindingInfo, BINDING_COUNT> DESCRIPTOR_SCHEME{{
        {.binding = BINDING_SAMPLERS      , .type = vk::DescriptorType::eSampler     , .stageFlags = vk::ShaderStageFlagBits::eAll, .count = MAX_SAMPLERS      , .bindingFlags = DESCRIPTOR_BINDING_FLAGS},
        {.binding = BINDING_SAMPLED_IMAGES, .type = vk::DescriptorType::eSampledImage, .stageFlags = vk::ShaderStageFlagBits::eAll, .count = MAX_SAMPLED_IMAGES, .bindingFlags = DESCRIPTOR_BINDING_FLAGS},
        {.binding = BINDING_STORAGE_IMAGES, .type = vk::DescriptorType::eStorageImage, .stageFlags = vk::ShaderStageFlagBits::eAll, .count = MAX_STORAGE_IMAGES, .bindingFlags = DESCRIPTOR_BINDING_FLAGS},
    }};

    static constexpr std::array<VulkanBindlessDescriptorIndex, BINDING_COUNT> EMPTY_SLOTS = [] {
        std::array<VulkanBindlessDescriptorIndex, BINDING_COUNT> slots{};
        slots.fill(INVALID_DESCRIPTOR_ID);
        return slots;
    }();

    VulkanDescriptorManager     _descriptorManager{};
    const VulkanDescriptorSets* _descriptorSet = nullptr;

    std::array<std::uint32_t, BINDING_COUNT> _nextIndex{};

    std::uint32_t _registeredSamplers = 0;

    std::vector<std::array<VulkanBindlessDescriptorIndex, BINDING_COUNT>> _slots{};
};

}
