#include "../Common/Common.hlsl"
#include "../Common/DaylightCommon.hlsl"
#include "../Common/DustCommon.hlsl"
#include "../Common/FogCommon.hlsl"

struct PS_IN
{
    float4 pos : SV_POSITION;
    float3 direction : TEXCOORD0;
};

cbuffer MaterialBuffer : register(b2)
{
    Material material;
}

Texture2D panorama : register(t0);
SamplerState panoramaSampler : register(s0);

// 0で元画像、1で標準の補正量。画像ファイル自体は変更しない。
static const float SKY_BLUE_STRENGTH = 1.0f;
static const float CLOUD_OPACITY = 0.78f; // 風に流れる雲の最大不透明度。

float3 EnhanceSkyBlue(float3 color)
{
    // 青が赤より強い領域を選択。白い雲や灰色の雲への色かぶりを抑える。
    float blueChroma = (color.b - color.r) / max(color.b, 0.001f);
    float skyMask = smoothstep(0.045f, 0.30f, blueChroma);
    skyMask *= smoothstep(0.0f, 0.07f, color.b - color.g);

    // 緑を残して空の明るさを保ち、赤を抑える。青は中間調を中心に持ち上げて白飛びを防ぐ。
    float3 vividBlue = color;
    vividBlue.r *= 0.45f;
    vividBlue.b += color.b * (1.0f - color.b) * 0.80f;
    return lerp(color, vividBlue, saturate(skyMask * SKY_BLUE_STRENGTH));
}

// 空の元画像に風で流れる雲を重ねる。地平線付近では雲を薄くして空の広がりを残す。
float3 ApplySkyClouds(float3 color, float3 direction, float3 toSun)
{
    float3 result = color;
    float2 uv = CloudUV(cameraPosition, direction);
    // 視野角が広がったときも遠くの雲がちらつかないよう、画面上で細かくなるほど薄くする。
    float footprint = max(length(ddx(uv)), length(ddy(uv)));
    float fade = CloudLayerFade(cameraPosition, direction);
    fade *= 1.0f - smoothstep(0.12f, 0.40f, footprint);
    [branch]
    if (fade > 0.0f)
    {
        float cover = CloudCover(uv);
        [branch]
        if (cover > 0.0f)
        {
            // 太陽側に雲が続く部分は青みのある陰にし、光が差し込む縁を暖かい白にする。
            float sunward = CloudCover(uv + WindCoordinates(toSun) * 0.24f);
            float light = saturate(1.0f - 0.80f * sunward + 0.15f * saturate(dot(direction, toSun)));
            float3 shade = float3(0.72f, 0.81f, 0.91f);
            float3 sunlit = float3(1.0f, 0.98f, 0.95f);
            float3 cloud = lerp(shade, sunlit, light);
            result = lerp(color, max(color, cloud), CLOUD_OPACITY * cover * fade);
        }
    }
    return result;
}

float4 main(PS_IN input) : SV_Target
{
    float3 direction = normalize(input.direction);
    float3 color;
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
        color = panorama.SampleLevel(panoramaSampler, uv, 0).rgb;
        color = EnhanceSkyBlue(color);
    }
    else
    {
        // テクスチャがない場合は高さに応じたグラデーションで空を描く。
        float3 horizon = float3(0.72f, 0.85f, 0.96f);
        float3 zenith = float3(0.12f, 0.36f, 0.72f);
        float3 nadir = float3(0.24f, 0.29f, 0.36f);
        color = direction.y >= 0.0f
            ? lerp(horizon, zenith, pow(saturate(direction.y), 0.6f))
            : lerp(horizon, nadir, saturate(-direction.y));
    }

    float3 toSun = SunDirection();
    color = ApplySkyClouds(color, direction, toSun);
    color = ApplySkyAtmosphere(color, direction, toSun);
    color = ApplyAirDust(color * material.diffuse.rgb, direction, AIR_DUST_RANGE, toSun);
    return float4(color, 1.0f);
}
