#include "SDLWindow.h"

#include "SDL3/SDL_mouse.h"
#include "debug/Logger.h"

namespace Noble {

namespace {
    constexpr Logger::Channel logger{"SDLWindow"};
}

namespace {
    Expected<void> checkResultSDL(const bool resultSDL) {

        if (!resultSDL) {
            return NB_FAIL("SDL", SDL_GetError());
        }

        return {};
    }
} // namespace

SDLWindow::~SDLWindow() {

    SDL_DestroyWindow(_window);

    _window   = nullptr;
    _windowID = 0;
}

Expected<SDL_Window*> SDLWindow::create(const WindowCreateInfo& info) {

    if (_window) {
        return NB_FAIL("SDL", "Failed to create window: window already exists.");
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;

    switch (info.graphicsAPI) {

        case GraphicsAPI::Vulkan:
            flags |= SDL_WINDOW_VULKAN;
            break;

        case GraphicsAPI::Metal:
            flags |= SDL_WINDOW_METAL;
            break;

        default:
            break;
    }

    _window = SDL_CreateWindow(
        info.title.c_str(),
        static_cast<int>(info.width),
        static_cast<int>(info.height),
        flags
    );

    NB_TRY(checkResultSDL(_window != nullptr));

    _extent.width  = info.width;
    _extent.height = info.height;
    _title         = info.title;

    int framebufferWidth; int framebufferHeight;
    NB_TRY(checkResultSDL(SDL_GetWindowSizeInPixels(_window, &framebufferWidth, &framebufferHeight)));

    _framebufferExtent.width  = framebufferWidth;
    _framebufferExtent.height = framebufferHeight;

    _windowID = SDL_GetWindowID(_window);

    return Expected(_window);
}

void SDLWindow::close() {

    SDL_DestroyWindow(_window);

    _window   = nullptr;
    _windowID = 0;
}

Expected<void> SDLWindow::show() const {
    return checkResultSDL(SDL_ShowWindow(_window));
}

Expected<void> SDLWindow::hide() const {
    return checkResultSDL(SDL_HideWindow(_window));
}

Expected<void> SDLWindow::resize(const int width, const int height) {

    NB_TRY(checkResultSDL(SDL_SetWindowSize(_window, width, height)));

    _extent.width  = width;
    _extent.height = height;

    return {};
}

Expected<void> SDLWindow::setTitle(std::string title) {

    NB_TRY(checkResultSDL(SDL_SetWindowTitle(_window, title.c_str())));

    _title = std::move(title);

    return {};
}

Expected<void> SDLWindow::setIcon(const Image& image) {

    if (!_window) {
        return NB_FAIL("SDL", "Failed to set window icon: window is null.");
    }

    if (!image.isValid()) {
        return NB_FAIL("SDL", "Failed to set window icon: invalid icon image.");
    }

    SDL_Surface* surface = SDL_CreateSurfaceFrom(
        image.width,
        image.height,
        SDL_PIXELFORMAT_RGBA32,
        image.pixels.get(),
        image.width * 4
    );

    NB_TRY(checkResultSDL(surface != nullptr));

    if (!SDL_SetWindowIcon(_window, surface)) {
        logger.error("Failed to set window icon: {}", SDL_GetError());
    }

    SDL_DestroySurface(surface);

    return {};
}

Expected<void> SDLWindow::setCursorCaptured(const bool captured) {

    // Only set relative mouse mode if it differs from the current mode
    if (SDL_GetWindowRelativeMouseMode(_window) == captured) {
        return {};
    }

    return checkResultSDL(SDL_SetWindowRelativeMouseMode(_window, captured));
}

} // namespace Noble
