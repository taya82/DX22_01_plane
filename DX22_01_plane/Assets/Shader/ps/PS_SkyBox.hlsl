#include "../Common/Common.hlsl"

struct PS_IN
{
    float4 pos : SV_POSITION;
    float3 direction : TEXCOORD0;
};

cbuffer MaterialBuffer : register(b0)
{
    Material material;
}

Texture2D panorama : register(t0);
SamplerState panoramaSampler : register(s0);

// 0で元画像、1で標準の補正量。画像ファイル自体は変更しない。
static const float SKY_BLUE_STRENGTH = 5.0f;

float3 EnhanceSkyBlue(float3 color)
{
    // 青が赤より強い領域を選択。白い雲や灰色の雲への色かぶりを抑える。
    float blueChroma = (color.b - color.r) / max(color.b, 0.001f);
    float skyMask = smoothstep(0.08f, 0.35f, blueChroma);
    skyMask *= smoothstep(-0.02f, 0.08f, color.b - color.g);

    // 青を加算して白飛びさせず、赤・緑を抑えて青の鮮やかさを出す。
    // 明暗や雲の模様は元画像を使い、空色のグラデーションは混ぜない。
    float3 vividBlue = color * float3(0.60f, 0.82f, 1.0f);
    return lerp(color, vividBlue, saturate(skyMask * SKY_BLUE_STRENGTH));
}

float4 main(PS_IN input) : SV_Target
{
    float3 direction = normalize(input.direction);
    if (material.textureEnable)
    {
        const float PI = 3.14159265359f;
        // +Zが画像の中央、+Yが画像の上端。横方向は既存のWrap samplerで接続する。
        float2 uv = float2(atan2(direction.x, direction.z) / (2.0f * PI) + 0.5f,
                          acos(clamp(direction.y, -1.0f, 1.0f)) / PI);
        uint width, height;
        panorama.GetDimensions(width, height);
        // 縦方向では上下の極がWrapで混ざらないようにする。
        float halfTexel = 0.5f / max((float) height, 1.0f);
        uv.y = clamp(uv.y, halfTexel, 1.0f - halfTexel);
        // 現在のTextureは1 mip。経度の継ぎ目で微分が跳ねる影響も避ける。
        float3 color = panorama.SampleLevel(panoramaSampler, uv, 0).rgb;
        color = EnhanceSkyBlue(color);
        return float4(color * material.diffuse.rgb, 1.0f);
    }

    // テクスチャなしでも利用できる、照明の影響を受けない空。
    float3 horizon = float3(0.72f, 0.85f, 0.96f);
    float3 zenith = float3(0.12f, 0.36f, 0.72f);
    float3 nadir = float3(0.24f, 0.29f, 0.36f);
    float3 color = direction.y >= 0.0f
        ? lerp(horizon, zenith, pow(saturate(direction.y), 0.6f))
        : lerp(horizon, nadir, saturate(-direction.y));
    return float4(color * material.diffuse.rgb, 1.0f);
}
