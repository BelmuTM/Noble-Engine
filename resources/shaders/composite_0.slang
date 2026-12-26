#include "include/common.slang"
#include "include/ambient_occlusion.slang"
#include "include/brdf.slang"

struct Composite0Push { uint depth; uint albedo; uint normal; uint specular; uint composite; uint samplerIndex; }
[[vk::push_constant]] ConstantBuffer<Composite0Push> push;

struct Light {
    float3 position;
    float3 color;
    float  intensity;
}

[shader("compute")]
[numthreads(16, 16, 1)]
void compMain(uint3 dispatchThreadID : SV_DispatchThreadID) {

    uint2 coords = dispatchThreadID.xy;

    if (any(coords >= frame.extent))
        return;

    float2 uv = float2(coords) / float2(frame.extent);

    float depth = sampleTexture(push.depth,  push.samplerIndex, uv, 0).r;

    if (depth < 0.000001) {
        storeImage(push.composite, coords, float4(0.0, 0.0, 0.0, 1.0));
        return;
    }

    float3 albedo   = sampleTexture(push.albedo  , push.samplerIndex, uv, 0).rgb;
    float3 normal   = sampleTexture(push.normal  , push.samplerIndex, uv, 0).rgb * 2.0 - 1.0;
    float3 specular = sampleTexture(push.specular, push.samplerIndex, uv, 0).rgb;

    float3 screenPosition = float3(uv, depth);
    float3 viewPosition   = screenToView(screenPosition, camera.projectionInverse);
    float3 worldPosition  = viewToWorld(viewPosition, camera.viewInverse) + camera.cameraPosition;
    float3 worldDirection = normalize(camera.cameraPosition - worldPosition);

    //float ao = SSAO(float(coords), viewPosition, worldToView(normal, camera.view));

    float3 rainbow = float3(
        sin(frame.frameTimeCounter * TAU / 6.0 + 0.0) * 0.5 + 0.5,
        sin(frame.frameTimeCounter * TAU / 6.0 + 2.0) * 0.5 + 0.5,
        sin(frame.frameTimeCounter * TAU / 6.0 + 4.0) * 0.5 + 0.5
    );

    const int LIGHTS_COUNT = 2;

    Light lights[LIGHTS_COUNT] = Light[LIGHTS_COUNT](
        Light(float3( -0.50,  0.70,  6.00), float3(0.97, 0.55, 0.13), 6.0),
        Light(float3(  4.50, -1.00,  1.00), rainbow                 , 2.0)
        /*
        Light(float3(  3.42,  4.81, -7.23), float3(0.91, 0.24, 0.38), 6.2),
        Light(float3( -8.15,  2.37,  5.61), float3(0.22, 0.76, 0.95), 3.4),
        Light(float3(  7.63, -0.42, -3.18), float3(0.98, 0.72, 0.19), 7.1),
        Light(float3( -2.91,  8.42, -9.14), float3(0.55, 0.25, 0.94), 4.8),
        Light(float3(  0.84,  3.16,  8.73), float3(0.18, 0.91, 0.54), 2.3),
        Light(float3( -6.47,  6.29, -1.52), float3(0.96, 0.39, 0.16), 5.7),
        Light(float3(  9.12,  1.84,  4.27), float3(0.31, 0.48, 0.99), 7.8),
        Light(float3( -4.23,  9.51,  2.63), float3(0.92, 0.19, 0.66), 3.1),
        Light(float3( -4.23,  9.51,  2.63), float3(0.92, 0.19, 0.66), 3.1),
        Light(float3( -4.23,  9.51,  2.63), float3(0.92, 0.19, 0.66), 3.1),
        Light(float3(  5.71,  5.38, -8.46), float3(0.24, 0.88, 0.83), 6.5),
        Light(float3( -9.31,  0.72, -4.85), float3(0.99, 0.58, 0.27), 1.9),
        Light(float3(  1.26,  7.14,  6.32), float3(0.67, 0.29, 0.98), 4.2),
        Light(float3( -7.82,  3.95,  9.18), float3(0.34, 0.96, 0.31), 7.4),
        Light(float3(  8.46,  8.73, -2.91), float3(0.95, 0.32, 0.48), 2.7),
        Light(float3( -1.54,  1.29, -6.73), float3(0.29, 0.61, 0.97), 5.3),
        Light(float3(  4.18,  6.82,  1.47), float3(0.98, 0.82, 0.25), 3.8),
        Light(float3( -5.69,  4.16, -8.27), float3(0.43, 0.94, 0.71), 6.9),
        Light(float3(  2.73,  9.23, -5.18), float3(0.87, 0.28, 0.91), 1.4),
        Light(float3( -8.74,  7.56,  3.82), float3(0.21, 0.83, 0.46), 4.6),
        Light(float3(  6.39,  2.48, -9.62), float3(0.99, 0.47, 0.22), 7.6),
        Light(float3( -3.18,  5.91,  7.24), float3(0.37, 0.52, 0.98), 2.1),
        Light(float3(  9.73,  0.18,  0.56), float3(0.94, 0.72, 0.42), 5.9),
        Light(float3( -6.21,  8.34, -3.67), float3(0.62, 0.23, 0.89), 3.6),
        Light(float3(  0.47,  4.72, -1.83), float3(0.27, 0.97, 0.79), 7.2),
        Light(float3( -9.68,  2.91,  8.51), float3(0.96, 0.36, 0.29), 4.4),
        Light(float3(  7.18,  6.47,  3.29), float3(0.48, 0.33, 0.97), 1.7),
        Light(float3( -2.46,  0.93, -9.37), float3(0.89, 0.91, 0.24), 6.7),
        Light(float3(  5.32,  8.16, -4.72), float3(0.23, 0.68, 0.95), 3.2),
        Light(float3( -7.39,  5.27,  1.94), float3(0.98, 0.43, 0.73), 5.1),
        Light(float3(  1.89,  3.64,  9.76), float3(0.35, 0.95, 0.39), 7.9),
        Light(float3( -4.81,  9.87, -2.14), float3(0.94, 0.64, 0.18), 2.5)
         */
    );

    lights[0].position.x += lerp(0.0, 5.5, sin(frame.frameTimeCounter));

    const float3 ambientLight = float3(5e-4);

    float3 directLight = float3(0.0);

    for (int i = 0; i < lights.getCount(); i++) {

        Light light = lights[i];

        float3 lightColor = light.color * light.intensity;

        float3 lightDirection = normalize(light.position - worldPosition);
        float  distToLight    = length(light.position - worldPosition);

        float NdotL = max0(dot(normalize(normal), lightDirection));

        float attenuation = NdotL / (distToLight * distToLight);

        directLight += lightColor * attenuation;

        float specular = computeSpecular(worldDirection, lightDirection, normal, specular.g, specular.b);

        directLight += lightColor * specular;
    }

    float3 lighting = albedo * (ambientLight + directLight);

    storeImage(push.composite, coords, float4(lighting, 1.0));
}
