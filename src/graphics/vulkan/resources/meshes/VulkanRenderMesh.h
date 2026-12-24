#pragma once

#include "core/render/draw/DrawFlags.h"

#include "graphics/vulkan/resources/materials/VulkanMaterialId.h"

namespace Noble {

class VulkanMesh;

struct VulkanRenderMesh {
    const VulkanMesh* mesh = nullptr;

    VulkanMaterialId materialId = INVALID_MATERIAL_ID;

    DrawFlags drawFlags = DrawFlags::Bit::Opaque;
};

} // namespace Noble
