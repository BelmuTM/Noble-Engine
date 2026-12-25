#pragma once

#include "debug/ErrorHandling.h"

#include "core/platform/Window.h"
#include "core/platform/WindowCreateInfo.h"

#include "core/input/InputManager.h"

namespace Noble {

class IPlatform {
public:
    virtual ~IPlatform() = default;

    virtual Expected<void> init() = 0;
    virtual void shutdown() = 0;

    virtual void pollEvents(InputManager& inputManager) = 0;

    [[nodiscard]] virtual Expected<Window*> createWindow(const WindowCreateInfo& info) = 0;

    virtual void destroyWindow(Window& window) = 0;
};

} // namespace Noble
