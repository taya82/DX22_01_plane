#include "../Common/Common.hlsl"

struct PS_IN
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
};

cbuffer MaterialBuffer : register(b0)
{
    Material material;
}

float4 main(in PS_IN input) : SV_Target
{
    // 頂点カラー × マテリアルのディフューズ色
    return input.col * material.diffuse;
}