[[vk::binding(0, 2)]] SamplerState samplers[];
[[vk::binding(1, 2)]] Texture2D    textures[];

float4 sampleTexture(uint textureIndex, uint samplerIndex, float2 uv) {
    return textures[textureIndex].Sample(samplers[samplerIndex], uv);
}
