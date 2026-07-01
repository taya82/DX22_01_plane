struct VS_IN
{
    float3 pos : POSITION0;
    float4 col : COLOR0;
    float2 tex : TEXCOORD0;
};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
    float2 tex : TEXCOORD0;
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

cbuffer TextureBuffer : register(b2)
{
    matrix matrixTex;
}

VS_OUT main(VS_IN input)
{
    VS_OUT output = (VS_OUT) 0;

    // --- 座標変換 ---
    matrix wvp;
    wvp = mul(world, view);
    wvp = mul(wvp, projection);
    
    output.pos = mul(float4(input.pos, 1.0f), wvp);
    
    // --- テクスチャUV変換 ---
    float4 uv;
    uv.xy = input.tex;
    uv.z = 0.0f;
    uv.w = 1.0f;
    uv = mul(uv, matrixTex);
    output.tex = uv.xy;
    
    // 頂点カラーはそのまま出力
    output.col = input.col;

    return output;
}