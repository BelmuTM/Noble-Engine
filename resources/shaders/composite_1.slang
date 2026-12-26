#include "include/common.slang"

struct Composite1Push { uint depth; uint normal; uint specular; uint composite; uint samplerIndex; }
[[vk::push_constant]] ConstantBuffer<Composite1Push> push;

#include "include/ss_raytracer.slang"

[shader("compute")]
[numthreads(16, 16, 1)]
void compMain(uint3 dispatchThreadID : SV_DispatchThreadID) {

    uint2 coords = dispatchThreadID.xy;

    if (any(coords >= frame.extent))
        return;

    float3 color = loadImage(push.composite, coords).rgb;

    float3 normal = sampleTexture(push.normal, push.samplerIndex, float2(coords), 0).rgb * 2.0 - 1.0;
    float  depth  = sampleTexture(push.depth , push.samplerIndex, float2(coords), 0).r;

    /*
    uint seed = initSeedRNG(coords);

    float3 viewNormal = worldToView(normal, camera.view);

    float3 screenPosition = float3(float2(coords) / float2(frame.extent), depth);
    float3 viewPosition   = screenToView(screenPosition, camera.projectionInverse);

    float3 rayDirection = reflect(normalize(viewPosition), viewNormal);

    float3 rayPosition;

    bool hit = raytrace(
        camera.projection,
        camera.projectionInverse,
        viewPosition + viewNormal * 1e-3,
        rayDirection,
        8.0,
        randF(seed),
        frame.extent,
        rayPosition
    );

    if (hit) {
        color += loadImage(push.composite, uint2(rayPosition.xy * float2(frame.extent))).rgb * 2.0;
    }
     */

    storeImage(push.composite, coords, float4(color, 1.0));
}
