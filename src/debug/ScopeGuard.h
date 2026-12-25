#pragma once

#include <algorithm>
#include <type_traits>

namespace Noble {

template<typename Function>
struct ScopeGuard {
    explicit ScopeGuard(Function func) : _func(std::move(func)) {}

    ScopeGuard(const ScopeGuard&)            = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;

    ScopeGuard(ScopeGuard&& other) noexcept
        : _func(std::move(other._func)), _active(other._active)
    {
        other._active = false;
    }

    ScopeGuard& operator=(ScopeGuard&&) = delete;

    ~ScopeGuard() noexcept {
        if (_active) {
            _func();
        }
    }

    void release() noexcept {
        _active = false;
    }

private:
    std::decay_t<Function> _func;

    bool _active = true;
};

} // namespace Noble
