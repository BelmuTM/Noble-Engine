#include "include/common.slang"

struct FinalPush { uint composite; uint samplerIndex; }
[[vk::push_constant]] ConstantBuffer<FinalPush> push;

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

[shader("fragment")]
void fragMain(VSOutput vertIn) : SV_TARGET {

    float3 color = sampleTexture(push.composite, push.samplerIndex, vertIn.uv).rgb;

    swapchainOutput = float4(color, 1.0);
}
