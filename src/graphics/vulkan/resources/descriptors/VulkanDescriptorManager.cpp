#include "VulkanDescriptorManager.h"

#include "graphics/vulkan/common/VulkanDebugger.h"

#include "VulkanDescriptorSets.h"

namespace Noble {

Expected<void> VulkanDescriptorManager::create(
    const vk::Device&             device,
    const VulkanDescriptorScheme& descriptorScheme,
    const std::uint32_t           framesInFlight,
    const std::uint32_t           setCount
) noexcept {
    _device         = device;
    _framesInFlight = framesInFlight;
    _setCount       = framesInFlight * setCount; // 1 set per frame in flight

    buildDescriptorScheme(descriptorScheme);

    NB_TRY(createSetLayout());
    NB_TRY(createPool());

    return {};
}

void VulkanDescriptorManager::destroy() noexcept {

    if (_descriptorPool && _device) {
        _device.destroyDescriptorPool(_descriptorPool);
        _descriptorPool = VK_NULL_HANDLE;
    }

    if (_descriptorSetLayout && _device) {
        _device.destroyDescriptorSetLayout(_descriptorSetLayout);
        _descriptorSetLayout = VK_NULL_HANDLE;
    }

    _device = VK_NULL_HANDLE;
}

Expected<VulkanDescriptorSets*> VulkanDescriptorManager::allocate() {

    auto sets = std::make_unique<VulkanDescriptorSets>(*this);

    NB_TRY(sets->allocate());

    VulkanDescriptorSets* setsPtr = sets.get();
    _descriptorSets.push_back(std::move(sets));

    return Expected(setsPtr);
}

Expected<void> VulkanDescriptorManager::allocateSets(
    std::vector<vk::DescriptorSet>&      descriptorSets,
    const vk::DescriptorSetAllocateInfo& descriptorSetInfo
) const {

    if (!_device) {
        return VK_FAIL("Failed to allocate descriptor sets: device is null.");
    }

    VK_CREATE(descriptorSets, _device.allocateDescriptorSets(descriptorSetInfo));

    return {};
}

void VulkanDescriptorManager::updateSets(const vk::WriteDescriptorSet& descriptorSetWrite) const {
    if (!_device) return;

    _device.updateDescriptorSets(descriptorSetWrite, {});
}

void VulkanDescriptorManager::buildDescriptorScheme(const VulkanDescriptorScheme& descriptorScheme) {

    _bindings.reserve(descriptorScheme.size());
    _poolSizes.reserve(descriptorScheme.size());

    for (const auto& [binding, type, stageFlags, count, bindingFlags] : descriptorScheme) {

        _bindings.emplace_back(binding, type, count, stageFlags, nullptr);
        _poolSizes.emplace_back(type, count * _setCount);

        _bindingFlags.push_back(bindingFlags);

        _hasBindingFlags |= static_cast<bool>(bindingFlags);
        _updateAfterBind |= static_cast<bool>(bindingFlags & vk::DescriptorBindingFlagBits::eUpdateAfterBind);
    }
}

Expected<void> VulkanDescriptorManager::createSetLayout() {

    if (!_device) {
        return VK_FAIL("Failed to create descriptor set layout: device is null.");
    }

    vk::DescriptorSetLayoutBindingFlagsCreateInfo flagsInfo{};
    flagsInfo.setBindingFlags(_bindingFlags);

    vk::DescriptorSetLayoutCreateInfo descriptorSetLayoutInfo{};
    descriptorSetLayoutInfo.setBindings(_bindings);

    if (_hasBindingFlags) {
        descriptorSetLayoutInfo.setPNext(&flagsInfo);
    }

    if (_updateAfterBind) {
        descriptorSetLayoutInfo.setFlags(vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool);
    }

    VK_CREATE(_descriptorSetLayout, _device.createDescriptorSetLayout(descriptorSetLayoutInfo));

    return {};
}

Expected<void> VulkanDescriptorManager::createPool() {

    if (!_device) {
        return VK_FAIL("Failed to create descriptor pool: device is null.");
    }

    vk::DescriptorPoolCreateFlags poolFlags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;

    if (_updateAfterBind) {
        poolFlags |= vk::DescriptorPoolCreateFlagBits::eUpdateAfterBind;
    }

    vk::DescriptorPoolCreateInfo descriptorPoolInfo{};
    descriptorPoolInfo
        .setFlags(poolFlags)
        .setMaxSets(_setCount)
        .setPoolSizes(_poolSizes);

    VK_CREATE(_descriptorPool, _device.createDescriptorPool(descriptorPoolInfo));

    return {};
}

} // namespace Noble
