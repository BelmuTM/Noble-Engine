#define SSAO_STRENGTH 2.0

#define SSAO_SAMPLES 16
#define SSAO_RADIUS  0.2

float SSAO(float2 coords, float3 viewPosition, float3 normal) {

    uint seed = initSeedRNG(coords);

    float occlusion = 0.0;

    for (int i = 0; i < SSAO_SAMPLES; i++) {

        float3 rayDirection = generateCosineVector(normal, rand2F(seed));
        float3 rayPosition  = viewPosition + rayDirection * SSAO_RADIUS;

        float2 sampleCoords = viewToScreen(rayPosition, camera.projection).xy;

        if (any(sampleCoords.lessThan(float2(0.0))) || !all(sampleCoords.lessThan(float2(1.0))))
            continue;

        float sampleDepth = sampleTexture(push.depth, push.samplerIndex, sampleCoords).r;

        float rayDepth = screenToView(float3(sampleCoords, sampleDepth), camera.projectionInverse).z;

        float contribution  = step(rayPosition.z + 1e-3, rayDepth);
              contribution *= quinticStep(0.0, 1.0, SSAO_RADIUS / abs(viewPosition.z - rayDepth));

        occlusion += contribution;
    }

    return saturate(1.0 - occlusion * SSAO_STRENGTH / SSAO_SAMPLES);
}
