#pragma once

#include "VulkanPassInfo.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphImage.h"

#include "graphics/vulkan/resources/images/VulkanImageState.h"

#include <vector>

namespace Noble {

struct VulkanPassTransition {
    VulkanGraphImage* resource = nullptr;
    VulkanImageState  srcState{};
    VulkanImageState  dstState{};
};

// Mutable, describes the pass state (data subject to hot reloading)
class VulkanPass {
public:
    using TransitionsVector = std::vector<VulkanPassTransition>;

    explicit VulkanPass(VulkanPassInfo info) : _passInfo(std::move(info)) {}

    ~VulkanPass() = default;

    VulkanPass(const VulkanPass&)            = delete;
    VulkanPass& operator=(const VulkanPass&) = delete;

    VulkanPass(VulkanPass&&)            = delete;
    VulkanPass& operator=(VulkanPass&&) = delete;

    // Getters

    [[nodiscard]] const VulkanPassInfo& getPassInfo() const noexcept { return _passInfo; }

    [[nodiscard]]       TransitionsVector& getEntryTransitions()       noexcept { return _entryTransitions; }
    [[nodiscard]] const TransitionsVector& getEntryTransitions() const noexcept { return _entryTransitions; }

    [[nodiscard]]       TransitionsVector& getExitTransitions()       noexcept { return _exitTransitions; }
    [[nodiscard]] const TransitionsVector& getExitTransitions() const noexcept { return _exitTransitions; }

    // Setters

    VulkanPass& addEntryTransition(const VulkanPassTransition& entryTransition) {
        _entryTransitions.push_back(entryTransition); return *this;
    }

    VulkanPass& addExitTransition(const VulkanPassTransition& exitTransition) {
        _exitTransitions.push_back(exitTransition); return *this;
    }

private:
    const VulkanPassInfo _passInfo;

    TransitionsVector _entryTransitions{};
    TransitionsVector _exitTransitions{};
};

} // namespace Noble
