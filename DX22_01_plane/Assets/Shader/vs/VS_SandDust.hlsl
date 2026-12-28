#include "../Common/Common.hlsl"
#include "../Common/DaylightCommon.hlsl"
#include "../Common/DustCommon.hlsl"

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

cbuffer ViewProjectionBuffer : register(b1)
{
    matrix view;
    matrix projection;
}

cbuffer SandDustBuffer : register(b2)
{
    DustInstance particles[256];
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

    // 車輪が巻き上げる砂煙は重なりやすいので、粒子の中心で求めた逆光を弱く反映する。
    float3 direction = particle.centreRadius.xyz - cameraPosition;
    direction *= rsqrt(max(dot(direction, direction), 1.0e-8f));
    float3 toSun = SunDirection();
    float visibility = CloudVisibility(particle.centreRadius.xyz, toSun);
    float3 backlight = DustBacklight(direction, toSun) * (0.24f * visibility);
    output.col = float4(1.0f + backlight, particle.angleOpacity.y);
    output.tex = uv;

    return output;
}
