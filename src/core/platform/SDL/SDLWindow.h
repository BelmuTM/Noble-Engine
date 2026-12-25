#pragma once

#include "core/platform/Window.h"
#include "core/platform/WindowCreateInfo.h"

#include <SDL3/SDL_video.h>

namespace Noble {

class SDLWindow final : public Window {
    friend class SDLPlatform;

public:
    using Window::resize;

    SDLWindow() = default;
    ~SDLWindow() override;

    [[nodiscard]] Expected<SDL_Window*> create(const WindowCreateInfo& info);

    void close() override;

    [[nodiscard]] Expected<void> show() const override;
    [[nodiscard]] Expected<void> hide() const override;

    [[nodiscard]] SDL_Window* nativeHandle() const noexcept { return _window; }

    [[nodiscard]] Expected<void> resize(int width, int height) override;

    [[nodiscard]] Expected<void> setTitle(std::string title) override;

    [[nodiscard]] Expected<void> setIcon(const Image& image) override;

    [[nodiscard]] Expected<void> setCursorCaptured(bool captured) override;

private:
    SDL_Window*  _window   = nullptr;
    SDL_WindowID _windowID = 0;
};

} // namespace Noble
