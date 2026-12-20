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

static const float PASS_ARRIVAL = 2.0f / 3.0f;
static const float3 PASS_WHITE = float3(1.0f, 1.0f, 1.0f);

// 光が合流する瞬間に四芒星を広げ、残りの時間で縮める。頂点付近だけ開口部にはみ出す。
float GetCrownSpark(float2 p, float progress)
{
    const float burst = smoothstep(PASS_ARRIVAL - 0.09f, PASS_ARRIVAL, progress)
                      * (1.0f - smoothstep(PASS_ARRIVAL, 1.0f, progress));
    const float2 offset = abs(p - float2(0.0f, 1.015f)) / float2(0.18f, 0.10f);
    const float2 rays = sqrt(offset);
    return burst - rays.x - rays.y;
}

// 内半径1の半円。中央を切り抜き、奥の車や砂地の深度を維持する。
float4 DrawGate(PS_IN input, bool finish)
{
    const float2 p = float2(input.tex.x * 2.0f - 1.0f, 1.0f - input.tex.y) * 1.12f;
    // 不透明なゲートの拡散色アルファには、通過演出の進行度（通常時は1）が入る。
    const float progress = material.diffuse.a;
    const bool passing = !finish && progress < 1.0f;
    float spark = 0.0f;
    if (passing && progress > PASS_ARRIVAL - 0.09f)
    {
        spark = GetCrownSpark(p, progress);
    }
    const float r = length(p);
    clip(spark > 0.0f ? 1.0f : min(r - 1.0f, 1.12f - r));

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
    if (passing)
    {
        // 左右の足元を0、頂点を1とする。白い光は先端を明るく、尾を淡くする。
        const float arc = 2.0f * min(angle, 1.0f - angle);
        const float behind = progress / PASS_ARRIVAL - arc;
        const float trail = smoothstep(-0.06f, 0.0f, behind) * (1.0f - smoothstep(0.0f, 0.32f, behind));
        const float head = 1.0f - smoothstep(0.0f, 0.09f, abs(behind));
        color = lerp(color, PASS_WHITE * lerp(0.78f, 1.0f, head), trail);
    }
    if (spark > 0.0f)
    {
        color = PASS_WHITE * lerp(0.78f, 1.0f, smoothstep(0.0f, 0.25f, spark));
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

// アーチごとに青い縁をぱっと点灯させ、次のアーチが出る間に消していく。
float4 WaveMain(PS_IN input) : SV_Target
{
    const float2 p = float2(input.tex.x * 2.0f - 1.0f, 1.0f - input.tex.y) * 1.12f;
    const float edge = abs(length(p) - 1.05f);
    const float glow = 1.0f - smoothstep(0.012f, 0.065f, edge);
    const float core = 1.0f - smoothstep(0.004f, 0.018f, edge);
    const float fade = 1.0f - smoothstep(0.28f, 1.0f, material.emission.a);
    const float alpha = (0.58f * glow + 0.42f * core) * fade;
    clip(alpha - 0.005f);
    return float4(material.emission.rgb, alpha);
}
