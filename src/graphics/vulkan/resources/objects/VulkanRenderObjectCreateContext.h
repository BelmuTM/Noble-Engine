#pragma once

#include <cstdint>

namespace Noble {

class AssetManager;
class ObjectManager;

class VulkanDevice;

class VulkanMaterialManager;
class VulkanMeshManager;

struct VulkanRenderObjectCreateContext {
    const ObjectManager* objectManager = nullptr;
    const AssetManager*  assetManager  = nullptr;

    const VulkanDevice* device = nullptr;

    VulkanMeshManager*     meshManager     = nullptr;
    VulkanMaterialManager* materialManager = nullptr;

    std::uint32_t framesInFlight = 0;
};

} // namespace Noble
