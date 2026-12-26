#include "include/common.slang"
#include "include/palette.slang"

struct PostProcessPush { uint depth; uint albedo; uint normal; uint specular; uint debug; uint composite; uint samplerIndex; }
[[vk::push_constant]] ConstantBuffer<PostProcessPush> push;

void quantizeColor(inout float3 color, float quantizationPeriod) {
    color = floor((color + quantizationPeriod * 0.5) / quantizationPeriod) * quantizationPeriod;
}

void ditherColor(inout float3 color, float2 coords, float quantizationPeriod) {
    color += (bayer4(coords) - 0.5) * quantizationPeriod;
}

void debugOutput(inout float3 color, float2 coords) {
    switch (frame.debugMode) {
        case DEBUG_DEPTH:    color  = sampleTexture(push.depth   , push.samplerIndex, coords, 0).r;   break;
        case DEBUG_ALBEDO:   color  = sampleTexture(push.albedo  , push.samplerIndex, coords, 0).rgb; break;
        case DEBUG_NORMAL:   color  = sampleTexture(push.normal  , push.samplerIndex, coords, 0).rgb; break;
        case DEBUG_SPECULAR: color  = sampleTexture(push.specular, push.samplerIndex, coords, 0).rgb; break;
        case DEBUG_MESH:     color += sampleTexture(push.debug   , push.samplerIndex, coords, 0).rgb; break;
        default: break;
    }
}

[shader("compute")]
[numthreads(16, 16, 1)]
void compMain(uint3 dispatchThreadID : SV_DispatchThreadID) {

    uint2 coords = dispatchThreadID.xy;

    if (any(coords >= frame.extent))
        return;

    float3 color = loadImage(push.composite, coords).rgb;

    color = linearToSrgb(color);

    const int   colorPaletteSize   = 8;
    const float quantizationPeriod = 1.0 / colorPaletteSize;

    //ditherColor(color, float2(coords), quantizationPeriod);
    //quantizeColor(color, quantizationPeriod);

    //applyColorPalette(color, bayer8(float2(coords)));

    debugOutput(color, float2(coords) / float2(frame.extent));

    storeImage(push.composite, coords, float4(color, 1.0));
}
