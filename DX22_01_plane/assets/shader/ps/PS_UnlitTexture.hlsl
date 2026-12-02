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

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in PS_IN input) :
    SV_Target
{
    float4 color;

    // Sample関数→テクスチャから該当のUV位置のピクセル色を取って来る
    if (material.textureEnable)
    {
        color = g_Texture.Sample(g_SamplerState, input.tex);
        color *= input.col * material.diffuse;
    }
    else
    {
        color = input.col * material.diffuse;
    }

    return color;
}