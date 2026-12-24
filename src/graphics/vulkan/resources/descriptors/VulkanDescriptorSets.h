#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/common/VulkanHeader.h"

#include "VulkanDescriptorManager.h"
#include "VulkanDescriptorInfo.h"

#include <vector>

namespace Noble {

class VulkanDescriptorSets {
public:
    explicit VulkanDescriptorSets(const VulkanDescriptorManager& descriptorManager) : _manager(&descriptorManager) {}

    ~VulkanDescriptorSets() = default;

    VulkanDescriptorSets(const VulkanDescriptorSets&)            = delete;
    VulkanDescriptorSets& operator=(const VulkanDescriptorSets&) = delete;

    VulkanDescriptorSets(VulkanDescriptorSets&&)            noexcept = default;
    VulkanDescriptorSets& operator=(VulkanDescriptorSets&&) noexcept = default;

    [[nodiscard]] Expected<void> allocate();

    void update(std::uint32_t frameIndex, const VulkanDescriptorInfo& info) const;

    template <typename DescriptorInfoCreateFunction>
    void updatePerFrame(DescriptorInfoCreateFunction&& makeInfo) const {

        if (!_manager) return;

        for (std::uint32_t frameIndex = 0; frameIndex < _manager->getFramesInFlight(); frameIndex++) {
            update(frameIndex, makeInfo(frameIndex));
        }
    }

    [[nodiscard]] const std::vector<vk::DescriptorSet>& getSets() const noexcept { return _descriptorSets; }

    [[nodiscard]] vk::DescriptorSet getSet(const std::uint32_t frameIndex) const noexcept {
        return _descriptorSets[frameIndex];
    }

private:
    const VulkanDescriptorManager* _manager = nullptr;

    std::vector<vk::DescriptorSet> _descriptorSets{};
};

} // namespace Noble
