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

float4 main(PS_IN input) : SV_Target
{
    // UVは壁面上の座標 [m]。発光色のxyzに同じ座標系の車の位置、wに経過時間 [s] が入る。
    const float2 p = input.tex;
    const float3 car = material.emission.xyz;
    const float time = material.emission.w;
    const float dist = length(float2(p.x - car.x, car.z));
    const float fade = 1.0f - smoothstep(material.ambient.x, material.ambient.y, dist);
    const float heightFade = 1.0f - smoothstep(12.0f, 55.0f, p.y - car.y);

    // 8m間隔の斜線を上へ流す。斜めから見て縞が細かくなるほど平均の濃さに近づける。
    const float phase = (p.x + p.y) / 8.0f - time * 0.25f;
    const float width = fwidth(phase);
    const float band = abs(frac(phase) - 0.5f);
    const float edge = max(0.015f, width * 0.5f);
    const float stripe = 1.0f - smoothstep(0.18f - edge, 0.18f + edge, band);
    const float detail = 1.0f - smoothstep(0.25f, 0.75f, width);
    const float rim = (1.0f - smoothstep(0.0f, 0.055f + edge, abs(band - 0.18f))) * detail;

    // 接触する付近だけ縞の縁を白く光らせ、帯の隙間からは景色が透けるようにする。
    const float close = 1.0f - smoothstep(4.0f, 15.0f, dist);
    const float3 color = lerp(material.diffuse.rgb, float3(0.85f, 1.0f, 1.0f), rim * (0.45f + 0.55f * close));
    const float pattern = 0.09f + 0.68f * lerp(0.36f, stripe, detail) + 0.38f * rim;
    const float alpha = material.diffuse.a * saturate(pattern * (1.0f + 0.3f * close)) * fade * heightFade;
    clip(alpha - 0.002f);
    return float4(color, alpha);
}
