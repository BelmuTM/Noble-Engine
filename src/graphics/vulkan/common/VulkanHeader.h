#pragma once

#ifdef _WIN32
#include <Windows.h>
#undef ERROR
#endif

#if defined(VULKAN_SDK) && defined(VULKAN_DEBUG_UTILS)
#define VULKAN_VALIDATION_LAYERS_ENABLED
#endif

#include <vulkan-headers/include/vulkan/vulkan.hpp>

#define VP_USE_OBJECT
#include <vulkan-profiles/vulkan_profiles.hpp>

namespace Noble {

static constexpr VpProfileProperties VULKAN_PROFILE = {
    .profileName = VP_KHR_ROADMAP_2024_NAME,
    .specVersion = VP_KHR_ROADMAP_2024_SPEC_VERSION
};

constexpr std::uint32_t VULKAN_VERSION = VK_API_VERSION_1_4;

} // namespace Noble
