#pragma once

#include <array>
#include <cassert>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace Noble {

struct Error {
    std::string domain;
    std::string message;
};

struct ErrorFrame {
    const char*   function;
    const char*   file;
    std::uint32_t line;
};

struct [[nodiscard]] Failure {
    static constexpr std::uint8_t MAX_FRAMES = 24;

    Error error;

    std::array<ErrorFrame, MAX_FRAMES> frames{};
    std::uint8_t count = 0;

    Failure() = default;

    Failure(Error _error, const ErrorFrame& frame) : error(std::move(_error)) {
        frames[count++] = frame;
    }

    Failure(const Failure&)            = default;
    Failure& operator=(const Failure&) = default;
    Failure(Failure&&)                 = default;
    Failure& operator=(Failure&&)      = default;

    Failure&& push(const ErrorFrame& frame) && {

        if (count < MAX_FRAMES) {
            frames[count++] = frame;

        } else {
            // Shift all frames one unit to the left
            for (std::uint8_t i = 1; i < MAX_FRAMES; ++i)
                frames[i - 1] = frames[i];

            frames[MAX_FRAMES - 1] = frame;
        }

        return std::move(*this);
    }

    // std::string overload

    static Failure makeFailure(
        const char*       domain,
        const ErrorFrame& frame,
        std::string       message
    ) {
        return Failure(
            Error{
                .domain  = domain,
                .message = std::move(message)
            },
            frame
        );
    }

    // std::format overload

    template<typename... Args>
    static Failure makeFailure(
        const char*                 domain,
        const ErrorFrame&           frame,
        std::format_string<Args...> fmt,
        Args&&...                   args
    ) {
        return Failure(
            Error{
                .domain  = domain,
                .message = std::format(fmt, std::forward<Args>(args)...)
            },
            frame
        );
    }
};

struct [[nodiscard]] Unexpected {
    Failure failure;

    explicit Unexpected(Failure fail) : failure(std::move(fail)) {}
};

template<typename T>
class [[nodiscard]] Expected {
    static_assert(!std::is_reference_v<T>);
    static_assert(!std::is_void_v<T>);

public:
    explicit Expected(const T& value) : _data(value) {}
    explicit Expected(T&& value) noexcept : _data(std::move(value)) {}

    Expected(Unexpected unexpected) : _data(std::move(unexpected.failure)) {}

    [[nodiscard]] bool failed() const noexcept {
        return !std::holds_alternative<T>(_data);
    }

    explicit operator bool() const noexcept {
        return !failed();
    }

    [[nodiscard]] T& value() noexcept {
        assert(!failed());
        return std::get<T>(_data);
    }

    [[nodiscard]] const T& value() const noexcept {
        assert(!failed());
        return std::get<T>(_data);
    }

    [[nodiscard]] Failure& failure() noexcept {
        assert(failed());
        return std::get<Failure>(_data);
    }

    [[nodiscard]] const Failure& failure() const noexcept {
        assert(failed());
        return std::get<Failure>(_data);
    }

private:
    std::variant<T, Failure> _data;
};

template<>
class [[nodiscard]] Expected<void> {
public:
    Expected() = default;

    Expected(Unexpected unexpected) : _failure(std::move(unexpected.failure)) {}

    [[nodiscard]] bool failed() const noexcept {
        return _failure.has_value();
    }

    explicit operator bool() const noexcept {
        return !failed();
    }

    [[nodiscard]] Failure& failure() {
        assert(_failure.has_value());
        return *_failure;
    }

    [[nodiscard]] const Failure& failure() const {
        assert(_failure.has_value());
        return *_failure;
    }

private:
    std::optional<Failure> _failure;
};

} // namespace Noble

// Error handling helper macros

#define NB_MAKE_ERROR_FRAME() \
    ::Noble::ErrorFrame{__FUNCTION__, __FILE__, __LINE__}

#define NB_FAIL(domain, fmt, ...)                      \
    ::Noble::Unexpected(::Noble::Failure::makeFailure( \
        domain,                                        \
        NB_MAKE_ERROR_FRAME(),                         \
        fmt __VA_OPT__(,) __VA_ARGS__                  \
    ))

#define NB_TRY(expr)                                   \
    do {                                               \
        auto _resultTry_ = (expr);                     \
        if (!_resultTry_) {                            \
            return ::Noble::Unexpected{                \
                std::move(_resultTry_.failure()).push( \
                    NB_MAKE_ERROR_FRAME()              \
                )                                      \
            };                                         \
        }                                              \
    } while (0)

#define NB_TRY_CATCH(exprTry, exprCatch)               \
    do {                                               \
        auto _resultTry_ = (exprTry);                  \
        if (!_resultTry_) {                            \
            (exprCatch);                               \
                                                       \
            return ::Noble::Unexpected{                \
                std::move(_resultTry_.failure()).push( \
                    NB_MAKE_ERROR_FRAME()              \
                )                                      \
            };                                         \
        }                                              \
    } while (0)

#define NB_TRY_ASSIGN(varOut, expr)                       \
    do {                                                  \
        auto _resultUnwrap_ = (expr);                     \
        if (!_resultUnwrap_)                              \
            return ::Noble::Unexpected{                   \
                std::move(_resultUnwrap_.failure()).push( \
                    NB_MAKE_ERROR_FRAME()                 \
                )                                         \
            };                                            \
        varOut = std::move(_resultUnwrap_.value());       \
    } while (0)
