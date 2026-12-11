/*
    [References]:
        McGuire, M., & Mara, M. (2014). Efficient GPU Screen-Space Ray Tracing. https://jcgt.org/published/0003/04/04/paper.pdf
*/

bool raytrace(
    float4x4 projection,
    float4x4 projectionInverse,
    float3 viewPosition,
    float3 rayDirection,
    float stride,
    float jitter,
    float2 resolution,
    out float3 rayPosition
) {
    // Scale the jitter to the stride in pixel size
    jitter *= stride;

    // DDA setup (McGuire & Mara, 2014)
    rayPosition   = viewToScreen(viewPosition, projection);
    rayDirection  = viewPosition + abs(viewPosition.z) * rayDirection;
    rayDirection  = viewToScreen(rayDirection, projection) - rayPosition;
    rayDirection *= minOf((step(0.0, rayDirection) - rayPosition) / rayDirection);

    rayPosition.xy  *= resolution;
    rayDirection.xy *= resolution;

    // Normalise the DDA ray step to walk a fixed amount of pixels per step
    rayDirection /= maxOf(abs(rayDirection.xy));

    // Upper screen-space bounds are XY = resolution - 1.0 and Z = 1.0
    float3 startPosition = rayPosition;
    float3 endPosition   = step(0.0, rayDirection) * float3(resolution - 1.0, 100.0);

    // Compute the minimal amount of steps to reach an upper bound on any axis
    float3 stepsToEndPosition    = (endPosition - startPosition) / rayDirection;
    // Extend the upper bound to guarantee full coverage of the far plane
           stepsToEndPosition.z += stride;

    // Clamp to the resolution to avoid marching forever
    float tMax = min(minOf(stepsToEndPosition), maxOf(resolution));
    float t    = jitter;

    float previousT = 0.0;

    bool intersected = false;

    // March until we reach the edge or intersect something
    while (t < tMax && !intersected) {

        rayPosition = startPosition + rayDirection * t;

        float previousZ = startPosition.z + rayDirection.z * previousT;
        float currentZ  = startPosition.z + rayDirection.z * t;

        float minZ = min(previousZ, currentZ);
        float maxZ = max(previousZ, currentZ);

        float depth = sampleTexture(push.depth,  push.samplerIndex, rayPosition.xy / resolution).r;

        if (maxZ >= depth && minZ <= depth) {
            intersected = true;
            break;
        }

        previousT = t;

        t += stride;
    }

    rayPosition.xy /= resolution;

    return intersected;
}
