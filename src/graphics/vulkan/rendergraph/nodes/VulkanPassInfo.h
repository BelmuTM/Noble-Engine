#pragma once

#include "core/debug/ErrorHandling.h"

#include "core/render/graph/PassResourceUse.h"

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

    std::vector<PassResourceUse> resources{};

    std::function<Expected<void>(VulkanRecordContext&)> record;

    static VulkanPassInfo Graphics(std::string _name) {
        return VulkanPassInfo(std::move(_name), VulkanPassType::Graphics);
    }

    static VulkanPassInfo Compute(std::string _name) {
        return VulkanPassInfo(std::move(_name), VulkanPassType::Compute);
    }

    VulkanPassInfo& resource(const PassResourceUse& use) {
        resources.emplace_back(use); return *this;
    }

    VulkanPassInfo& colorAttachment(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::ColorAttachment); return *this;
    }

    VulkanPassInfo& depthAttachment(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::DepthAttachment); return *this;
    }

    VulkanPassInfo& sampledRead(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::SampledRead); return *this;
    }

    VulkanPassInfo& storageRead(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::StorageRead); return *this;
    }

    VulkanPassInfo& storageWrite(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::StorageWrite); return *this;
    }

    VulkanPassInfo& storageReadWrite(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::StorageReadWrite); return *this;
    }

    VulkanPassInfo& transferSrc(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::TransferSrc); return *this;
    }

    VulkanPassInfo& transferDst(const GraphResourceId id) {
        resources.emplace_back(id, ResourceUsage::TransferDst); return *this;
    }

    VulkanPassInfo& execute(const std::function<Expected<void>(VulkanRecordContext&)>& recordFunction) {
        record = recordFunction; return *this;
    }

private:
    explicit VulkanPassInfo(std::string _name, const VulkanPassType _type)
        : name(std::move(_name)), type(_type) {}
};

} // namespace Noble
