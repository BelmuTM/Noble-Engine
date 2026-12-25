#include "SDLPlatform.h"

#include "core/platform/SDL/SDLWindow.h"
#include "core/platform/SDL/SDLInputTranslate.h"

#include <SDL3/SDL.h>

#include <ranges>

namespace Noble {

SDLPlatform::~SDLPlatform() {
    shutdown();
}

Expected<void> SDLPlatform::init() {

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return NB_FAIL("SDL", "Failed to init SDL: {}", SDL_GetError());
    }

    return {};
}

void SDLPlatform::shutdown() {
    _windows.clear();
    SDL_Quit();
}

void SDLPlatform::pollEvents(InputManager& inputManager) {

    SDL_Event event;

    while (SDL_PollEvent(&event)) {

        switch (event.type) {

            case SDL_EVENT_QUIT:
                for (const auto& window : _windows | std::views::values) {
                    window->setShouldClose(true);
                }
                break;

            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            case SDL_EVENT_WINDOW_RESIZED:
            {
                auto windowsIt = _windows.find(event.window.windowID);

                if (windowsIt == _windows.end()) {
                    break;
                }

                SDLWindow* window = windowsIt->second.get();

                switch (event.type) {

                    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                        window->setShouldClose(true);
                        break;

                    case SDL_EVENT_WINDOW_RESIZED:

                        window->_extent = Extent2D(
                            static_cast<std::uint32_t>(event.window.data1),
                            static_cast<std::uint32_t>(event.window.data2)
                        );

                        break;

                    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:

                        window->_framebufferExtent = Extent2D(
                            static_cast<std::uint32_t>(event.window.data1),
                            static_cast<std::uint32_t>(event.window.data2)
                        );

                        break;

                    default:
                        break;
                }

                break;
            }

            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:

                if (!event.key.repeat) {

                    inputManager.onKeyEvent(
                        SDLInputTranslate::toKey(event.key.scancode),
                        event.key.down
                    );
                }

                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:

                inputManager.onMouseButtonEvent(
                    SDLInputTranslate::toMouseButton(event.button.button),
                    event.button.down
                );

                break;

            case SDL_EVENT_MOUSE_MOTION:
                inputManager.onMouseMoveEvent(event.motion.x, event.motion.y, event.motion.xrel, event.motion.yrel);
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                inputManager.onMouseScrollEvent(event.wheel.x, event.wheel.y);
                break;

            default:
                break;
        }
    }
}

Expected<Window*> SDLPlatform::createWindow(const WindowCreateInfo& info) {

    auto window = std::make_unique<SDLWindow>();

    NB_TRY(window->create(info));

    const SDL_WindowID id = SDL_GetWindowID(window->_window);

    Window* windowPtr = window.get();

    _windows.emplace(id, std::move(window));

    return Expected(windowPtr);
}

void SDLPlatform::destroyWindow(Window& window) {

    const auto& windowSDL = dynamic_cast<SDLWindow&>(window);
    const auto  windowsIt = _windows.find(windowSDL._windowID);

    if (windowsIt == _windows.end()) {
        return;
    }

    _windows.erase(windowsIt);
}

} // namespace Noble
