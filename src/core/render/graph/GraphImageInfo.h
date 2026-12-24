#pragma once

#include "core/render/types/Format.h"

#include "core/render/graph/GraphImageSize.h"
#include "core/render/graph/GraphResource.h"

#include <cstdint>
#include <string>

namespace Noble {

struct GraphImageInfo {
    std::string name = "Undefined_Image";

    Format format = Format::Undefined;

    GraphImageSize size{};

    GraphResourceType type = GraphResourceType::Transient;

    std::uint32_t mipLevels = 1;

    GraphImageInfo& setName(const std::string& _name) noexcept {
        name = _name; return *this;
    }

    GraphImageInfo& setFormat(const Format _format) noexcept {
        format = _format; return *this;
    }

    GraphImageInfo& setSize(const GraphImageSize& _size) noexcept {
        size = _size; return *this;
    }

    GraphImageInfo& setType(const GraphResourceType _type) noexcept {
        type = _type; return *this;
    }

    GraphImageInfo& setMipLevels(const std::uint32_t _mipLevels) noexcept {
        mipLevels = _mipLevels; return *this;
    }
};

} // namespace Noble
