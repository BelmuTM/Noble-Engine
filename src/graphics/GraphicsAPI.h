#pragma once

#include "core/debug/ErrorHandling.h"
#include "core/platform/Window.h"

#include "core/scene/objects/ObjectManager.h"

#include "core/render/frame/FramePacket.h"

#include "core/assets/AssetManager.h"

namespace Noble {

class GraphicsAPI {
public:
    GraphicsAPI()          = default;
    virtual ~GraphicsAPI() = default;

    [[nodiscard]] virtual Expected<void> init(
        Window&              window,
        const AssetManager&  assetManager,
        const ObjectManager& objectManager
    ) = 0;

    virtual void shutdown() = 0;

    virtual Expected<void> drawFrame(const FramePacket& frame) = 0;
};

} // namespace Noble
