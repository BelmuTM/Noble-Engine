[[vk::binding(0, 2)]] SamplerState        samplers[];
[[vk::binding(1, 2)]] Texture2D           textures[];
[[vk::binding(2, 2)]] RWTexture2D<float4> images[];

float4 sampleTexture(uint textureIndex, uint samplerIndex, float2 uv) {
    return textures[textureIndex].Sample(samplers[samplerIndex], uv);
}

float4 sampleTexture(uint textureIndex, uint samplerIndex, float2 uv, uint level) {
    return textures[textureIndex].SampleLevel(samplers[samplerIndex], uv, level);
}

float4 loadImage(uint imageIndex, uint2 coords) {
    return images[imageIndex].Load(coords);
}

void storeImage(uint imageIndex, uint2 coords, float4 value) {
    images[imageIndex].Store(coords, value);
}
