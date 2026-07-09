#include "../common.hlsl"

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

Texture2D    g_Texture      : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in PS_IN input) : SV_Target
{
    float4 color;

    if (material.textureEnable)
    {
        // テクスチャカラー × ライティング済み頂点カラー
        color = g_Texture.Sample(g_SamplerState, input.tex) * input.col;
    }
    else
    {
        color = input.col;
    }

    return color;
}
