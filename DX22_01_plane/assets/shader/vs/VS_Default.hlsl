struct VS_IN
{
    float3 pos : POSITION0;
    float4 col : COLOR0;
};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
};

cbuffer WorldBuffer : register(b0)
{
    matrix world;
}

cbuffer ViewProjectionBuffer : register(b1)
{
    matrix view;
    matrix projection;
}

VS_OUT main(VS_IN input)
{
    VS_OUT output = (VS_OUT) 0;

    // --- 座標変換 ---
    matrix wvp;
    wvp = mul(world, view);
    wvp = mul(wvp, projection);
    
    output.pos = mul(float4(input.pos, 1.0f), wvp);
    
    // 頂点カラーはそのまま出力
    output.col = input.col;

    return output;
}