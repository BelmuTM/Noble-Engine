#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphResource.h"

#include <functional>
#include <string>
#include <vector>

class VulkanRecordContext;

// Immutable, describes the pass identity
struct VulkanPassDescriptor {
    std::string name = "Undefined_Pass";

    std::vector<VulkanPassResourceUse> resources{};

    std::function<Expected<void>(VulkanRecordContext&)> record;

    explicit VulkanPassDescriptor(std::string _name) : name(std::move(_name)) {}

    VulkanPassDescriptor& resource(const VulkanPassResourceUse& use) {
        resources.emplace_back(use); return *this;
    }

    VulkanPassDescriptor& colorAttachment(const VulkanGraphResourceId id) {
        resources.emplace_back(id, "", VulkanGraphResourceUsage::ColorAttachment); return *this;
    }

    VulkanPassDescriptor& depthAttachment(const VulkanGraphResourceId id) {
        resources.emplace_back(id, "", VulkanGraphResourceUsage::DepthAttachment); return *this;
    }

    VulkanPassDescriptor& sampledRead(const VulkanGraphResourceId id, const std::string& binding) {
        resources.emplace_back(id, binding, VulkanGraphResourceUsage::SampledRead); return *this;
    }

    VulkanPassDescriptor& execute(const std::function<Expected<void>(VulkanRecordContext&)>& recordFunction) {
        record = recordFunction; return *this;
    }
};
