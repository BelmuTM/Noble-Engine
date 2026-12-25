#pragma once

#include "debug/ErrorHandling.h"

#include "core/render/types/Extent.h"
#include "core/assets/images/Image.h"

#include <string>

namespace Noble {

class Window {
public:
    virtual ~Window() = default;

    virtual void close() = 0;

    [[nodiscard]] virtual Expected<void> show() const = 0;
    [[nodiscard]] virtual Expected<void> hide() const = 0;

    [[nodiscard]] Extent2D getExtent() const noexcept { return _extent; }
    [[nodiscard]] Extent2D getFramebufferExtent() const noexcept { return _framebufferExtent; }

    [[nodiscard]] const std::string& getTitle() const noexcept { return _title; }

    [[nodiscard]] bool shouldClose() const noexcept { return _shouldClose; }

    [[nodiscard]] virtual Expected<void> resize(int width, int height) = 0;

    [[nodiscard]] Expected<void> resize(const Extent2D extent) {
        return resize(static_cast<int>(extent.width), static_cast<int>(extent.height));
    }

    [[nodiscard]] virtual Expected<void> setTitle(std::string title) = 0;

    [[nodiscard]] virtual Expected<void> setIcon(const Image& image) = 0;

    [[nodiscard]] virtual Expected<void> setCursorCaptured(bool captured) = 0;

protected:
    void setShouldClose(const bool shouldClose) noexcept {
        _shouldClose = shouldClose;
    }

    Extent2D _extent{};
    Extent2D _framebufferExtent{};

    std::string _title = "Undefined_Window";

    bool _shouldClose = false;
};

} // namespace Noble
