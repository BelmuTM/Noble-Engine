#pragma once

#include "core/render/DrawFlags.h"

#include "graphics/vulkan/resources/materials/VulkanMaterialId.h"

class VulkanMesh;

struct VulkanRenderMesh {
    const VulkanMesh* mesh = nullptr;

    VulkanMaterialId materialId = INVALID_MATERIAL_ID;

    DrawFlags drawFlags = DrawFlags::Bit::Opaque;
};
