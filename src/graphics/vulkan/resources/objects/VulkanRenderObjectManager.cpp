#include "VulkanRenderObjectManager.h"

#include "debug/Logger.h"
#include "debug/ScopedTimer.h"

namespace Noble {

namespace {
    constexpr Logger::Channel logger{"VulkanRenderObjectManager"};
}

Expected<void> VulkanRenderObjectManager::create(const VulkanRenderObjectCreateContext& context) noexcept {
    _context = context;

    // Create objects buffer
    NB_TRY(_objectBuffer.create(*context.device, context.framesInFlight, MAX_RENDER_OBJECTS * sizeof(ObjectDataGPU)));

    // Load textures

    ScopedTimer renderObjectTimer([](const std::string& name, auto duration) {
        logger.info("{} took {} ms", name, duration.count());
    });

    renderObjectTimer.start("Uploading GPU textures");

    NB_TRY(context.materialManager->loadTextures(context.assetManager->getTextures()));

    renderObjectTimer.stop();

    // Create render objects

    NB_TRY(createRenderObjects(context.objectManager->getObjects()));

    return {};
}

void VulkanRenderObjectManager::destroy() noexcept {
    _objectBuffer.destroy();
}

Expected<void> VulkanRenderObjectManager::createRenderObjects(const ObjectManager::ObjectsVector& objects) {

    _renderObjects.reserve(objects.size());

    for (std::uint32_t i = 0; i < objects.size(); i++) {

        if (i >= MAX_RENDER_OBJECTS) {
            logger.warning(
                "Failed to create render object: reached object buffer capacity ({}), skipping \"{}\" and all following objects.",
                MAX_RENDER_OBJECTS, objects[i]->getModel().name
            );
            break;
        }

        _renderObjects.push_back(std::make_unique<VulkanRenderObject>());

        NB_TRY(
            _renderObjects.back()->create(
                i, objects[i].get(), _context.meshManager, _context.materialManager, _context.framesInFlight
            )
        );
    }

    rebuildRenderItems();

    return {};
}

void VulkanRenderObjectManager::rebuildRenderItems() {

    _renderItems.clear();

    for (const auto& renderObject : _renderObjects) {
        for (const VulkanRenderMesh& renderMesh : renderObject->getMeshes()) {
            _renderItems.emplace_back(renderMesh, renderObject->getInstanceHandle());
        }
    }
}

void VulkanRenderObjectManager::updateObjects(const std::uint32_t frameIndex) const {

    for (const auto& renderObject : _renderObjects) {

        // Propagate CPU-side changes to the GPU data
        renderObject->sync();

        // Upload only if this frame's buffer is outdated
        if (!renderObject->isDirty(frameIndex)) {
            continue;
        }

        _objectBuffer.updateMemory(
            frameIndex,
            renderObject->getGPUData(),
            renderObject->getInstanceHandle().objectIndex * sizeof(ObjectDataGPU)
        );

        renderObject->clearDirty(frameIndex);
    }
}

} // namespace Noble
