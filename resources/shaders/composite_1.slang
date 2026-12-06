#include "include/bindless.slang"
#include "include/common.slang"
#include "include/uniforms.slang"
#include "include/color.slang"
#include "include/transforms.slang"
#include "include/palette.slang"

struct Composite1Push { uint depth; uint albedo; uint normal; uint debug; uint composite; uint samplerIndex; }
[[vk::push_constant]] ConstantBuffer<Composite1Push> push;

struct VSInput {
    uint id : SV_VertexID;
};

struct VSOutput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    float2 uv = float2((input.id & 1) * 2.0, (input.id >> 1) * 2.0);

    VSOutput output;
    output.uv       = uv;
    output.position = float4(uv * 2.0 - 1.0, 0.0, 1.0);

    return output;
}

layout (location = 0) out float4 swapchainOutput;

void quantizeColor(inout float3 color, float quantizationPeriod) {
    color = floor((color + quantizationPeriod * 0.5) / quantizationPeriod) * quantizationPeriod;
}

void ditherColor(inout float3 color, float2 coords, float quantizationPeriod) {
    color += (bayer4(coords) - 0.5) * quantizationPeriod;
}

void debugOutput(inout float3 color, float2 coords) {
    switch (uniforms.debugMode) {
        case DEBUG_ALBEDO: color  = sampleTexture(push.albedo, push.samplerIndex, coords).rgb; break;
        case DEBUG_NORMAL: color  = sampleTexture(push.normal, push.samplerIndex, coords).rgb; break;
        case DEBUG_DEPTH:  color  = sampleTexture(push.depth,  push.samplerIndex, coords).r;   break;
        case DEBUG_MESH:   color += sampleTexture(push.debug,  push.samplerIndex, coords).rgb; break;
        default: break;
    }
}

[shader("fragment")]
void fragMain(VSOutput vertIn) : SV_TARGET {
    float2 resolution = float2(uniforms.viewWidth, uniforms.viewHeight);

    float2 coords = vertIn.uv * resolution;

    float3 color = sampleTexture(push.composite, push.samplerIndex, vertIn.uv).rgb;

    const int   colorPaletteSize   = 8;
    const float quantizationPeriod = 1.0 / colorPaletteSize;

    //ditherColor  (color, coords, quantizationPeriod);
    //quantizeColor(color, quantizationPeriod);

    debugOutput(color, vertIn.uv);

    color = linearToSrgb(color);

    //applyColorPalette(color, bayer8(coords));

    swapchainOutput = float4(color, 1.0);
}
