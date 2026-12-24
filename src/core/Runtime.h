#pragma once

#include "core/engine/Engine.h"

#include "core/platform/Window.h"
#include "core/platform/WindowContext.h"

#include "core/input/InputManager.h"

#include "core/scene/camera/Camera.h"
#include "core/scene/camera/ICameraBehavior.h"

#include "core/assets/AssetManager.h"
#include "core/scene/objects/ObjectManager.h"

#include "core/render/frame/FramePacket.h"

#include "graphics/vulkan/VulkanRenderer.h"

#include <atomic>

namespace Noble {

class Runtime {
public:
    explicit Runtime(const Scene& scene, std::atomic<bool>& runningFlag);

    ~Runtime() = default;

    [[nodiscard]] Expected<void> init();

    void shutdown();

    void run();

private:
    void renderLoop();

    std::atomic<bool>& _running;

    DebugState _debugState{};

    Window        _window;
    InputManager  _inputManager{};
    WindowContext _windowContext{};

    Camera                           _camera{};
    std::unique_ptr<ICameraBehavior> _cameraBehavior{};

    std::array<FramePacket, Engine::FRAMES_IN_FLIGHT> _framePackets{};

    std::atomic<std::uint32_t> _producedFrame{0};
    std::atomic<std::uint32_t> _consumedFrame{0};

    std::atomic<std::uint32_t> _framerate;

    VulkanRenderer _renderer{};

    AssetManager  _assetManager{};
    ObjectManager _objectManager{_assetManager};

    std::thread _renderThread;
};

} // namespace Noble
