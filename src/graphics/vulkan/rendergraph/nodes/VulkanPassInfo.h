#pragma once

#include "core/debug/ErrorHandling.h"

#include "graphics/vulkan/rendergraph/resources/VulkanGraphImage.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace Noble {

class VulkanRecordContext;

enum class VulkanPassType : std::uint8_t { Graphics, Compute };

// Immutable, describes the pass identity
struct VulkanPassInfo {
    std::string name = "Undefined_Pass";

    VulkanPassType type = VulkanPassType::Graphics;

    std::vector<VulkanPassResourceUse> resources{};

    std::function<Expected<void>(VulkanRecordContext&)> record;

    static VulkanPassInfo Graphics(std::string _name) {
        return VulkanPassInfo(std::move(_name), VulkanPassType::Graphics);
    }

    static VulkanPassInfo Compute(std::string _name) {
        return VulkanPassInfo(std::move(_name), VulkanPassType::Compute);
    }

    VulkanPassInfo& resource(const VulkanPassResourceUse& use) {
        resources.emplace_back(use); return *this;
    }

    VulkanPassInfo& colorAttachment(const VulkanGraphResourceId id) {
        resources.emplace_back(id, VulkanGraphResourceUsage::ColorAttachment); return *this;
    }

    VulkanPassInfo& depthAttachment(const VulkanGraphResourceId id) {
        resources.emplace_back(id, VulkanGraphResourceUsage::DepthAttachment); return *this;
    }

    VulkanPassInfo& sampledRead(const VulkanGraphResourceId id) {
        resources.emplace_back(id, VulkanGraphResourceUsage::SampledRead); return *this;
    }

    VulkanPassInfo& storageRead(const VulkanGraphResourceId id) {
        resources.emplace_back(id, VulkanGraphResourceUsage::StorageRead); return *this;
    }

    VulkanPassInfo& storageWrite(const VulkanGraphResourceId id) {
        resources.emplace_back(id, VulkanGraphResourceUsage::StorageWrite); return *this;
    }

    VulkanPassInfo& storageReadWrite(const VulkanGraphResourceId id) {
        resources.emplace_back(id, VulkanGraphResourceUsage::StorageReadWrite); return *this;
    }

    VulkanPassInfo& execute(const std::function<Expected<void>(VulkanRecordContext&)>& recordFunction) {
        record = recordFunction; return *this;
    }

private:
    explicit VulkanPassInfo(std::string _name, const VulkanPassType _type)
        : name(std::move(_name)), type(_type) {}
};

}
