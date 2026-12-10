#include "include/common.slang"
#include "include/uniforms.slang"

struct VSInput {
    float3 position  : POSITION;
    float3 normal    : NORMAL;
    float4 tangent   : TANGENT;
    float3 color     : COLOR;
    float2 texCoords : TEXCOORD0;
};

struct InstanceHandle {
    uint objectIndex;
    uint materialIndex;
};

struct ObjectData {
    float4x4 modelMatrix;
    float4x4 normalMatrix;
    float3   debugColor;
};

[[vk::binding(0, 1)]] StructuredBuffer<ObjectData>     objects;
[[vk::binding(1, 1)]] StructuredBuffer<InstanceHandle> instances;

struct VSOutput {
    float4 position : SV_Position;
    float3 color    : COLOR;
};

[shader("vertex")]
VSOutput vertMain(VSInput input, uint instanceID : SV_InstanceID, uint baseInstance : SV_StartInstanceLocation) {

    InstanceHandle instance = instances[baseInstance + instanceID];
    ObjectData     object   = objects[instance.objectIndex];

    float4 worldPosition = mul(object.modelMatrix, float4(input.position, 1.0));

    VSOutput output;
    output.position = mul(camera.projection, mul(camera.view, worldPosition));
    output.color    = object.debugColor;

    return output;
}

layout (location = 0) out float4 debugBuffer;

[shader("fragment")]
void fragMain(VSOutput vertIn) : SV_TARGET {

    if (frame.debugMode != DEBUG_MESH) discard;

    debugBuffer = float4(vertIn.color, 1.0);
}
