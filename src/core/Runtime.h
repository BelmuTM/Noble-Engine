#pragma once

#include "core/engine/Engine.h"

#include "core/platform/IPlatform.h"
#include "core/platform/Window.h"

#include "core/input/InputManager.h"

#include "core/scene/camera/Camera.h"
#include "core/scene/camera/ICameraBehavior.h"

#include "core/assets/AssetManager.h"
#include "core/scene/objects/ObjectManager.h"

#include "core/render/frame/FramePacket.h"

#include "graphics/vulkan/platform/IVulkanSurfaceProvider.h"

#include "graphics/IRenderer.h"

#include <atomic>
#include <memory>

namespace Noble {

class Runtime {
public:
    explicit Runtime(const Scene& scene, std::atomic<bool>& runningFlag);

    ~Runtime() = default;

    [[nodiscard]] Expected<void> init();

    void shutdown() const;

    void run();

private:
    void renderLoop();

    std::atomic<bool>& _running;

    std::unique_ptr<IPlatform> _platform{};
    Window*                    _window{};

    InputManager _inputManager{};

    Camera                           _camera{};
    std::unique_ptr<ICameraBehavior> _cameraBehavior{};

    std::unique_ptr<IVulkanSurfaceProvider> _surfaceProvider{};

    std::unique_ptr<IRenderer> _renderer{};

    AssetManager  _assetManager{};
    ObjectManager _objectManager{_assetManager};

    DebugState _debugState{};

    std::thread _renderThread;

    std::array<FramePacket, Engine::FRAMES_IN_FLIGHT> _framePackets{};

    std::atomic<std::uint32_t> _producedFrame{0};
    std::atomic<std::uint32_t> _consumedFrame{0};

    std::atomic<std::uint32_t> _framerate;
};

} // namespace Noble
