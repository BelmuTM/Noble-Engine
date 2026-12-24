#pragma once

#include "core/render/frame/CameraUniforms.h"
#include "core/render/frame/FrameUniforms.h"

namespace Noble {

struct FramePacket {
    FrameUniforms frameUniforms{};
    CameraUniforms cameraUniforms{};
};

} // namespace Noble
