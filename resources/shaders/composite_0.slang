#include "include/common.slang"
#include "include/ambient_occlusion.slang"

struct Composite0Push { uint depth; uint albedo; uint normal; uint composite; uint samplerIndex; }
[[vk::push_constant]] ConstantBuffer<Composite0Push> push;

[shader("compute")]
[numthreads(16, 16, 1)]
void compMain(uint3 dispatchThreadID : SV_DispatchThreadID) {

    uint2 coords = dispatchThreadID.xy;

    if (any(coords >= frame.extent))
        return;

    float2 uv = float2(coords) / float2(frame.extent);

    float3 albedo = sampleTexture(push.albedo, push.samplerIndex, uv, 0).rgb;
    float3 normal = sampleTexture(push.normal, push.samplerIndex, uv, 0).rgb * 2.0 - 1.0;
    float  depth  = sampleTexture(push.depth,  push.samplerIndex, uv, 0).r;

    if (depth < 0.000001) {
        storeImage(push.composite, coords, float4(0.0, 0.0, 0.0, 1.0));
        return;
    }

    float3 screenPosition = float3(uv, depth);
    float3 viewPosition   = screenToView(screenPosition, camera.projectionInverse);
    float3 worldPosition  = viewToWorld(viewPosition, camera.viewInverse) + camera.cameraPosition;

    //float ao = SSAO(float(coords), viewPosition, worldToView(normal, camera.view));

    float3 lightPosition0 = float3(-0.5, 0.7, 6.0);
    float3 lightPosition1 = float3(4.5, -1.0, 1.0);

    lightPosition0.x += lerp(0.0, 5.5, sin(frame.frameTimeCounter));

    float3 lightDirection0 = normalize(lightPosition0 - worldPosition.xyz);
    float3 lightDirection1 = normalize(lightPosition1 - worldPosition.xyz);

    float NdotL0 = max(0.0, dot(normalize(normal), lightDirection0));
    float NdotL1 = max(0.0, dot(normalize(normal), lightDirection1));

    float dist0 = length(lightPosition0 - worldPosition.xyz);
    float dist1 = length(lightPosition1 - worldPosition.xyz);

    const float lightIntensity0 = 8.0;
    const float lightIntensity1 = 1.0;

    float attenuation0 = lightIntensity0 / (dist0 * dist0);
    float attenuation1 = lightIntensity1 / (dist1 * dist1);

    float3 rainbow;
    rainbow.r = sin(frame.frameTimeCounter * TAU / 6.0 + 0.0) * 0.5 + 0.5;
    rainbow.g = sin(frame.frameTimeCounter * TAU / 6.0 + 2.0) * 0.5 + 0.5;
    rainbow.b = sin(frame.frameTimeCounter * TAU / 6.0 + 4.0) * 0.5 + 0.5;

    const float3 lightColor0 = float3(0.969, 0.549, 0.125);
    float3 lightColor1 = rainbow;

    const float3 ambientLight = float3(5e-4);

    float3 directLight = lightColor0 * NdotL0 * attenuation0 + lightColor1 * NdotL1 * attenuation1;

    float3 lighting = albedo * (ambientLight + directLight);

    //float meow;

    storeImage(push.composite, coords, float4(lighting, 1.0));
}
