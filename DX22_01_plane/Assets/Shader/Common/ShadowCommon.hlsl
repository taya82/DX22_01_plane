Texture2D<float> shadowMap : register(t1);
SamplerComparisonState shadowSampler : register(s1);

cbuffer ShadowBuffer : register(b4)
{
    matrix lightViewProjection;
    float4 shadowParameters; // enabled, comparison bias, strength, unused
};

cbuffer ShadowObjectBuffer : register(b5)
{
    float4 shadowObjectParameters;
};

float ProxyVisibility(float3 worldPosition)
{
    float result = 1;
    if (shadowParameters.x > 0.5f && shadowObjectParameters.x > 0.5f)
    {
        float4 p = mul(float4(worldPosition, 1), lightViewProjection);
        float3 ndc = p.xyz / p.w;
        float2 uv = ndc.xy * float2(.5, -.5) + .5;
        if (all(uv >= 0) && all(uv <= 1) && ndc.z >= 0 && ndc.z <= 1)
        {
            float lit = shadowMap.SampleCmpLevelZero(shadowSampler, uv, ndc.z - shadowParameters.y);
            float edge = min(min(uv.x, uv.y), min(1 - uv.x, 1 - uv.y));
            result = 1 - (1 - lit) * shadowParameters.z * saturate(edge * 20);
        }
    }
    return result;
}
