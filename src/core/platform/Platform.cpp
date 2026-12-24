#include "Platform.h"

#include <GLFW/glfw3.h>

#include <cstdint>
#include <vector>

namespace Noble::Platform {

    Expected<void> init() {
        if (!glfwInit()) {
            return NB_FAIL("GLFW", "Failed to init GLFW context.");
        }

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        return {};
    }

    void shutdown() {
        glfwTerminate();
    }

    std::vector<const char*> getRequiredExtensions() {
        std::uint32_t count;
        const char** extensions = glfwGetRequiredInstanceExtensions(&count);
        if (!extensions || count == 0) return {};
        return {extensions, extensions + count};
    }

} // namespace Noble::Platform
