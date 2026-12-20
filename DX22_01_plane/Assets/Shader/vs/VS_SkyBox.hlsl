// BoxMeshの先頭要素であるPOSITIONだけを読む。UVや法線には依存しない。
struct VS_IN
{
    float3 pos : POSITION0;
};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float3 direction : TEXCOORD0;
};

cbuffer ViewProjectionBuffer : register(b1)
{
    matrix view;
    matrix projection;
}

VS_OUT main(VS_IN input)
{
    VS_OUT output;
    // カメラの平行移動とGameObjectのTransformを使わず、常にカメラを中心に描く。
    float3 viewPosition = mul(input.pos, (float3x3) view);
    output.pos = mul(float4(viewPosition, 1.0f), projection);
    // 通常の深度（クリア値1）で、ニア・ファー距離によらず最遠に置く。
    output.pos.z = output.pos.w;
    output.direction = input.pos;
    return output;
}
