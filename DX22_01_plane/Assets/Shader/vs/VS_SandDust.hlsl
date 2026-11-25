struct VS_OUT
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
    float2 tex : TEXCOORD0;
};

struct DustInstance
{
    float4 centreRadius;
    float4 angleOpacity;
};

cbuffer SandDustBuffer : register(b0)
{
    DustInstance particles[256];
}

cbuffer ViewProjectionBuffer : register(b1)
{
    matrix view;
    matrix projection;
}

VS_OUT main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    VS_OUT output = (VS_OUT) 0;
    DustInstance particle = particles[instanceId];

    // 左上・右上・左下・右下の順で板を作り、粒子ごとに輪郭の向きを変える。
    float2 uv = float2(vertexId & 1, vertexId >> 1);
    float2 corner = (uv * 2.0f - 1.0f) * float2(1.0f, -1.0f);
    float s, c;
    sincos(particle.angleOpacity.x, s, c);
    float2 offset = float2(c * corner.x - s * corner.y, s * corner.x + c * corner.y);

    // ビュー空間で板を広げるので、カメラが回り込んでも正面を向く。
    float4 centre = mul(float4(particle.centreRadius.xyz, 1.0f), view);
    centre.xy += offset * particle.centreRadius.w;
    output.pos = mul(centre, projection);
    output.col = float4(1.0f, 1.0f, 1.0f, particle.angleOpacity.y);
    output.tex = uv;

    return output;
}
