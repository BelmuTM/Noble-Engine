#pragma once

#include "core/input/Key.h"
#include "core/input/MouseButton.h"

#include "SDL3/SDL_mouse.h"
#include <SDL3/SDL_scancode.h>

namespace Noble::SDLInputTranslate {

    [[nodiscard]] constexpr Key toKey(const SDL_Scancode scancode) noexcept {

        switch (scancode) {
            case SDL_SCANCODE_W:      return Key::W;
            case SDL_SCANCODE_A:      return Key::A;
            case SDL_SCANCODE_S:      return Key::S;
            case SDL_SCANCODE_D:      return Key::D;
            case SDL_SCANCODE_Q:      return Key::Q;
            case SDL_SCANCODE_E:      return Key::E;
            case SDL_SCANCODE_SPACE:  return Key::Space;
            case SDL_SCANCODE_TAB:    return Key::Tab;
            case SDL_SCANCODE_LSHIFT: return Key::LeftShift;
            case SDL_SCANCODE_LCTRL:  return Key::LeftControl;

            default:                  return Key::Unknown;
        }
    }

    [[nodiscard]] constexpr MouseButton toMouseButton(const std::uint8_t button) noexcept {

        switch (button) {
            case SDL_BUTTON_LEFT:   return MouseButton::Left;
            case SDL_BUTTON_RIGHT:  return MouseButton::Right;
            case SDL_BUTTON_MIDDLE: return MouseButton::Middle;

            default:                return MouseButton::Unknown;
        }
    }

} // namespace Noble::SDLInputTranslate
