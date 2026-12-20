#include "VulkanBindlessDescriptorTable.h"

namespace Noble {

Expected<void> VulkanBindlessDescriptorTable::create(const vk::Device& device) noexcept {

    NB_TRY(_descriptorManager.create(device, getDescriptorScheme(), 1, 1));

    NB_TRY_ASSIGN(_descriptorSet, _descriptorManager.allocate());

    return {};
}

void VulkanBindlessDescriptorTable::destroy() noexcept {
    _descriptorManager.destroy();

    _descriptorSet = nullptr;

    _registeredSamplers = 0;
}

Expected<VulkanBindlessDescriptorIndex> VulkanBindlessDescriptorTable::allocate(
    const VulkanBindlessDescriptorBinding binding
) {
    const auto  slot = static_cast<std::size_t>(binding);
    const auto& cfg  = DESCRIPTOR_SCHEME[slot];

    if (_nextIndex[slot] >= cfg.count) {
        return VK_FAIL(
            "Failed to allocate " + vk::to_string(cfg.type)
            + " descriptor index: reached maximum descriptor capacity (" + std::to_string(cfg.count) + ")."
        );
    }

    return Expected(_nextIndex[slot]++);
}

Expected<VulkanBindlessDescriptorIndex> VulkanBindlessDescriptorTable::acquire(
    const VulkanBindlessHandle            handle,
    const VulkanBindlessDescriptorBinding binding
) {

    auto& descriptorIndex = _slots[handle][static_cast<std::uint32_t>(binding)];

    // If no descriptor for that binding, allocate it
    if (descriptorIndex == INVALID_DESCRIPTOR_ID) {
        NB_TRY_ASSIGN(descriptorIndex, allocate(binding));
    }

    return Expected(descriptorIndex);
}

Expected<VulkanBindlessDescriptorIndex> VulkanBindlessDescriptorTable::bind(
    const VulkanBindlessHandle            handle,
    const VulkanBindlessDescriptorBinding binding,
    const VulkanDescriptorInfo&           info
) {
    VulkanBindlessDescriptorIndex descriptorIndex;
    NB_TRY_ASSIGN(descriptorIndex, acquire(handle, binding));

    update(binding, descriptorIndex, info);

    return Expected(descriptorIndex);
}

void VulkanBindlessDescriptorTable::update(
    const VulkanBindlessDescriptorBinding binding,
    const VulkanBindlessDescriptorIndex   descriptorIndex,
    VulkanDescriptorInfo                  info
) const {
    const auto  slot = static_cast<std::size_t>(binding);
    const auto& cfg  = DESCRIPTOR_SCHEME[slot];

    info.type         = cfg.type;
    info.binding      = cfg.binding;
    info.arrayElement = descriptorIndex;

    _descriptorSet->update(0, info);
}

Expected<void> VulkanBindlessDescriptorTable::syncSamplerDescriptors(const VulkanSamplerManager& samplerManager) {

    while (_registeredSamplers < samplerManager.getSamplersCount()) {

        VulkanBindlessDescriptorIndex descriptorIndex;
        NB_TRY_ASSIGN(descriptorIndex, allocate(VulkanBindlessDescriptorBinding::Sampler));

        update(
            VulkanBindlessDescriptorBinding::Sampler,
            descriptorIndex,
            VulkanDescriptorInfo::makeSamplerInfo(samplerManager.getSampler(_registeredSamplers), BINDING_SAMPLERS)
        );

        _registeredSamplers++;
    }

    return {};
}

}
