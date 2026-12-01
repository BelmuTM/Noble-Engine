#include "VulkanBindlessDescriptorTable.h"

Expected<void> VulkanBindlessDescriptorTable::create(const vk::Device& device) noexcept {

    TRY(_descriptorManager.create(device, getDescriptorScheme(), 1, 1));

    TRY_ASSIGN(_descriptorSet, _descriptorManager.allocate());

    return {};
}

void VulkanBindlessDescriptorTable::destroy() noexcept {
    _descriptorManager.destroy();

    _descriptorSet = nullptr;
}

Expected<VulkanBindlessDescriptorIndex> VulkanBindlessDescriptorTable::allocate(
    const VulkanBindlessDescriptorBinding binding
) {

    const auto slot = static_cast<std::size_t>(binding);

    if (_nextIndex[slot] >= CAPACITIES[slot]) {
        return VK_FAIL("Failed to allocate a bindless descriptor index: the binding is full.");
    }

    return Expected(_nextIndex[slot]++);
}

void VulkanBindlessDescriptorTable::update(
    const VulkanBindlessDescriptorBinding binding,
    const VulkanBindlessDescriptorIndex   index,
    VulkanDescriptorInfo                  info
) const {
    const auto slot = static_cast<std::size_t>(binding);

    assert(_descriptorSet && index < _nextIndex[slot]);

    info.type         = TYPES[slot];
    info.binding      = static_cast<std::uint32_t>(binding);
    info.arrayElement = index;

    _descriptorSet->updateDescriptorSets(info, 0);
}
