#pragma once

#include "core/render/frame/CameraUniforms.h"
#include "core/render/frame/FrameUniforms.h"

struct FramePacket {
    FrameUniforms frameUniforms;
    CameraUniforms cameraUniforms;
};
