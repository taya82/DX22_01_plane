#include "../Common/Common.hlsl"

struct PS_IN
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
    float2 tex : TEXCOORD0;
};

cbuffer MaterialBuffer : register(b0)
{
    Material material;
}

// 内半径1の半円。中央を切り抜き、奥の車や砂地の深度を維持する。
float4 DrawGate(PS_IN input, bool finish)
{
    const float2 p = float2(input.tex.x * 2.0f - 1.0f, 1.0f - input.tex.y) * 1.12f;
    const float r = length(p);
    clip(min(r - 1.0f, 1.12f - r));

    const float band = (r - 1.0f) / 0.12f;
    const float angle = atan2(p.y, p.x) / 3.14159265f;
    float3 color = material.diffuse.rgb;
    if (band < 0.12f || band > 0.88f)
    {
        color *= 0.28f;
    }
    else if (finish)
    {
        const float cell = floor(angle * 32.0f) + floor(band * 2.0f);
        color *= lerp(1.0f, 0.22f, fmod(cell, 2.0f));
    }
    else if (frac(angle * 16.0f) < 0.055f)
    {
        color *= 0.48f;
    }
    return float4(color, 1.0f);
}

float4 main(PS_IN input) : SV_Target
{
    return DrawGate(input, false);
}

float4 GoalMain(PS_IN input) : SV_Target
{
    return DrawGate(input, true);
}
