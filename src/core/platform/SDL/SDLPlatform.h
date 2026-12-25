#pragma once

#include "core/platform/IPlatform.h"
#include "core/platform/WindowCreateInfo.h"

#include <SDL3/SDL_video.h>

#include <memory>
#include <unordered_map>

namespace Noble {

class SDLWindow;

class SDLPlatform final : public IPlatform {
public:
    ~SDLPlatform() override;

    Expected<void> init() override;

    void shutdown() override;

    void pollEvents(InputManager& inputManager) override;

    [[nodiscard]] Expected<Window*> createWindow(const WindowCreateInfo& info) override;

    void destroyWindow(Window& window) override;

private:
    std::unordered_map<SDL_WindowID, std::unique_ptr<SDLWindow>> _windows{};
};

} // namespace Noble
