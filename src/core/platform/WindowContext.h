#pragma once

namespace Noble {

class Window;
class InputManager;

struct WindowContext {
    Window*       window       = nullptr;
    InputManager* inputManager = nullptr;
};

} // namespace Noble
