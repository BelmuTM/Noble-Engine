#include "Runtime.h"

#include "core/multithreading/ThreadRegistry.h"

#include "core/platform/SDL/SDLPlatform.h"
#include "core/platform/SDL/SDLWindow.h"
#include "core/platform/SDL/vulkan/SDLVulkanSurfaceProvider.h"

#include "core/scene/camera/CameraFreeFly.h"

#include "graphics/vulkan/VulkanRenderer.h"

#include <chrono>
#include <thread>

namespace Noble {

Runtime::Runtime(const Scene& scene, std::atomic<bool>& runningFlag)
    : _running(runningFlag)
{
    _objectManager.addScene(scene);
}

Expected<void> Runtime::init() {

    _platform = std::make_unique<SDLPlatform>();

    NB_TRY(_platform->init());

    NB_TRY_ASSIGN(_window, _platform->createWindow({1280, 720, "Noble Engine", GraphicsAPI::Vulkan}));

    const Image* windowIcon;
    NB_TRY_ASSIGN(windowIcon, _assetManager.getImageManager().loadBlocking(std::string(RESOURCES_DIR) + "icon.png"));

    NB_TRY(_window->setIcon(*windowIcon));

    // Keybinds
    KeyMap keyMap{};
    keyMap.bind(Key::W, InputAction::MoveForward);
    keyMap.bind(Key::A, InputAction::MoveLeft);
    keyMap.bind(Key::S, InputAction::MoveBackward);
    keyMap.bind(Key::D, InputAction::MoveRight);
    keyMap.bind(Key::Space, InputAction::MoveUp);
    keyMap.bind(Key::LeftControl, InputAction::MoveDown);
    keyMap.bind(Key::E, InputAction::RollClockwise);
    keyMap.bind(Key::Q, InputAction::RollAntiClockwise);
    keyMap.bind(Key::LeftShift, InputAction::IncreaseSpeed);
    keyMap.bind(Key::Tab, InputAction::ToggleDebugView);

    _inputManager.setKeyMap(keyMap);

    _objectManager.createObjects();

    _cameraBehavior = std::make_unique<CameraFreeFly>(_camera, _inputManager);

    _surfaceProvider = std::make_unique<SDLVulkanSurfaceProvider>(dynamic_cast<SDLWindow&>(*_window));

    _renderer = std::make_unique<VulkanRenderer>(*_surfaceProvider, Engine::FRAMES_IN_FLIGHT);

    NB_TRY(_renderer->init(_window->getFramebufferExtent(), _assetManager, _objectManager));

    return {};
}

void Runtime::shutdown() const {

    _running.store(false, std::memory_order_relaxed);

    _renderer->shutdown();
    _platform->shutdown();
}

void Runtime::run() {

    _renderThread = std::thread(&Runtime::renderLoop, this);

    using highResolutionClock = std::chrono::high_resolution_clock;

    auto previousTime = highResolutionClock::now();

    std::uint32_t frameIndex = 0;

    while (_running && !_window->shouldClose()) {

        _inputManager.resetState();

        _platform->pollEvents(_inputManager);

        while (_producedFrame - _consumedFrame.load(std::memory_order_acquire) >= Engine::FRAMES_IN_FLIGHT) {
            std::this_thread::yield();
        }

        auto currentTime = highResolutionClock::now();

        const float deltaTime = std::chrono::duration<float>(currentTime - previousTime).count();

        previousTime = currentTime;

        if (_inputManager.isPressed(InputAction::ToggleDebugView)) {
            _debugState.incrementMode();

            Logger::debug("Set debug mode to {}", _debugState.debugMode);
        }

        const Extent2D& extent = _window->getFramebufferExtent();

        const auto titleResult = _window->setTitle(std::format(
            "Noble Engine | {} FPS | {} Triangles",
            _framerate.load(std::memory_order_relaxed), 0
        ));
        if (titleResult.failed()) Logger::error(titleResult.failure());

        _cameraBehavior->update(deltaTime);

        const auto cursorResult = _window->setCursorCaptured(_cameraBehavior->requestCursorCapture());
        if (cursorResult.failed()) Logger::error(cursorResult.failure());

        _camera.setAspectRatio(static_cast<float>(extent.width) / static_cast<float>(extent.height));

        auto& [frameUniforms, cameraUniforms] = _framePackets[frameIndex % Engine::FRAMES_IN_FLIGHT];

        frameUniforms.update(extent, _debugState);

        cameraUniforms.update(_camera);

        _producedFrame.fetch_add(1, std::memory_order_release);

        ++frameIndex;
    }

    _running.store(false, std::memory_order_relaxed);

    if (_renderThread.joinable()) {
        _renderThread.join();
    }
}

void Runtime::renderLoop() {
    ThreadScope renderScope("RenderThread");

    using highResolutionClock = std::chrono::high_resolution_clock;

    auto lastFpsUpdate = highResolutionClock::now();

    int      frameCount = 0;
    uint32_t frameIndex = 0;

    while (_running) {
        // Wait for engine to produce a frame
        while (_consumedFrame >= _producedFrame.load(std::memory_order_acquire)) {
            if (!_running) return;
            std::this_thread::yield();
        }

        const auto& framePacket = _framePackets[frameIndex % Engine::FRAMES_IN_FLIGHT];

        auto frameDraw = _renderer->drawFrame(framePacket);
        if (frameDraw.failed()) Logger::error(frameDraw.failure());

        _consumedFrame.fetch_add(1, std::memory_order_release);

        ++frameIndex;
        ++frameCount;

        const auto   currentTime         = highResolutionClock::now();
        const double timeSinceLastUpdate = std::chrono::duration<double>(currentTime - lastFpsUpdate).count();

        if (timeSinceLastUpdate >= 1) {
            _framerate.store(static_cast<int>(frameCount / timeSinceLastUpdate), std::memory_order_relaxed);

            frameCount    = 0;
            lastFpsUpdate = currentTime;
        }
    }
}

} // namespace Noble
