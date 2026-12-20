cbuffer ProxyBuffer : register(b0)
{
    matrix worldLightViewProjection;
};

// One unit cube, reused for every caster. No mesh vertex/index buffers or node animation.
static const float3 corners[8] =
{
    float3(-.5, -.5, -.5), float3(.5, -.5, -.5), float3(.5, .5, -.5), float3(-.5, .5, -.5),
    float3(-.5, -.5, .5), float3(.5, -.5, .5), float3(.5, .5, .5), float3(-.5, .5, .5)
};

static const uint indices[36] =
{
    0, 1, 2, 0, 2, 3, 4, 6, 5, 4, 7, 6, 0, 4, 5, 0, 5, 1,
    3, 2, 6, 3, 6, 7, 0, 3, 7, 0, 7, 4, 1, 5, 6, 1, 6, 2
};

float4 main(uint id : SV_VertexID) : SV_POSITION
{
    return mul(float4(corners[indices[id]], 1), worldLightViewProjection);
}
