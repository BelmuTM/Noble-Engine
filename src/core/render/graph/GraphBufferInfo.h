#pragma once

#include <cstdint>
#include <string>

namespace Noble {

struct GraphBufferInfo {
    std::string   name = "Undefined_Buffer";
    std::uint64_t size = 0;

    GraphBufferInfo& setName(const std::string& _name) noexcept {
        name = _name; return *this;
    }

    GraphBufferInfo& setSize(const std::uint64_t _size) noexcept {
        size = _size; return *this;
    }
};

} // namespace Noble
