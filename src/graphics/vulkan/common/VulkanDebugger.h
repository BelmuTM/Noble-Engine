#pragma once

#include "core/debug/ErrorHandling.h"

#include <glm/vec3.hpp>
#include <vulkan/vulkan.hpp>

#include <string>

#ifdef NB_FAIL
#define VK_FAIL(fmt, ...) \
    NB_FAIL("Vulkan", fmt __VA_OPT__(,) __VA_ARGS__)
#endif

namespace Noble::VulkanDebugger {

    // vk::Result error handling helper functions

    std::string formatVulkanErrorMessage(const std::string& expression, vk::Result result);

    void logVulkanError(const std::string& message);

    // From C-style to HPP-style
    inline vk::Result extractVkResult(const vk::Result result) {
        return result;
    }

    inline vk::Result extractVkResult(VkResult result) {
        return static_cast<vk::Result>(result);
    }

    template<typename T>
    vk::Result extractVkResult(const vk::ResultValue<T>& resultValue) {
        return resultValue.result;
    }

    inline Unexpected makeVkFailure(const char* exprStr, const vk::Result result, const ErrorFrame& errorFrame) {
        return Unexpected(Failure::makeFailure(
            "Vulkan",
            errorFrame,
            formatVulkanErrorMessage(exprStr, result)
        ));
    }

    template<typename ResultType>
    Expected<void> VK_CHECK(const char* exprStr, const ResultType& result, const ErrorFrame& errorFrame) {

        const vk::Result res = extractVkResult(result);

        if (res != vk::Result::eSuccess) {
            return makeVkFailure(exprStr, res, errorFrame);
        }

        return {};
    }

    template<typename ResultType>
    void VK_CHECK_LOG(const char* exprStr, const ResultType& result) {

        const vk::Result res = extractVkResult(result);

        if (res != vk::Result::eSuccess) {
            logVulkanError(formatVulkanErrorMessage(exprStr, res));
        }
    }

    template<typename T>
    Expected<T> VK_FROM_RESULT(const char* exprStr, const vk::ResultValue<T>& resultValue, const ErrorFrame& errorFrame) {

        const vk::Result res = extractVkResult(resultValue.result);

        if (res != vk::Result::eSuccess) {
            return makeVkFailure(exprStr, res, errorFrame);
        }

        return Expected<T>(std::move(resultValue.value));
    }

    // Debug labels helper functions

#ifdef VULKAN_DEBUG_UTILS

    void beginLabel(
        vk::CommandBuffer                        commandBuffer,
        const vk::detail::DispatchLoaderDynamic& dispatchLoader,
        const std::string&                       name,
        const glm::vec3&                         color = {1.0f, 1.0f, 1.0f}
    );

    void endLabel(vk::CommandBuffer commandBuffer, const vk::detail::DispatchLoaderDynamic& dispatchLoader);

#else

    void beginLabel(
        vk::CommandBuffer                        commandBuffer,
        const vk::detail::DispatchLoaderDynamic& dispatchLoader,
        const std::string&                       name,
        const glm::vec3&                         color
    );

    void endLabel(vk::CommandBuffer commandBuffer, const vk::detail::DispatchLoaderDynamic& dispatchLoader);

#endif
} // namespace Noble::VulkanDebugger

// vk::Result error handling helper macros

#define VK_EXPECT(expr) \
    ::Noble::VulkanDebugger::VK_FROM_RESULT(#expr, (expr), NB_MAKE_ERROR_FRAME())

#define VK_FIRE_AND_FORGET(expr) \
    ::Noble::VulkanDebugger::VK_CHECK_LOG(#expr, (expr))

#define VK_RESULT(expr, failurePtr)                                                 \
    ([&](const ::Noble::ErrorFrame& _frame_) {                                      \
        auto _r = (expr);                                                           \
        if (::Noble::VulkanDebugger::extractVkResult(_r) != vk::Result::eSuccess) { \
            if (failurePtr)                                                         \
                *failurePtr = ::Noble::VulkanDebugger::makeVkFailure(               \
                    #expr,                                                          \
                    ::Noble::VulkanDebugger::extractVkResult(_r),                   \
                    _frame_                                                         \
                ).failure;                                                          \
        }                                                                           \
        return _r;                                                                  \
    }(NB_MAKE_ERROR_FRAME()))

#define VK_TRY(expr)                                                                                \
    do {                                                                                            \
        auto _resultTry_ = ::Noble::VulkanDebugger::VK_CHECK(#expr, (expr), NB_MAKE_ERROR_FRAME()); \
        if (_resultTry_.failed())                                                                   \
            return ::Noble::Unexpected{std::move(_resultTry_.failure())};                           \
    } while (0)

#define VK_CREATE(varOut, expr)                                              \
    do {                                                                     \
        auto _resultCreate_ = VK_EXPECT(expr);                               \
        if (!_resultCreate_)                                                 \
            return ::Noble::Unexpected{std::move(_resultCreate_.failure())}; \
        varOut = std::move(_resultCreate_.value());                          \
    } while (0)
