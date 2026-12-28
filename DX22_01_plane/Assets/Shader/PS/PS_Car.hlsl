#include "../Common/Common.hlsl"
#include "../Common/DaylightCommon.hlsl"
#include "../Common/ShadowCommon.hlsl"

struct PS_IN
{
    float4 pos : SV_POSITION;
    float4 worldPos : POSITION0;
    float4 nrm : NORMAL0;
    float4 col : COLOR0;
    float2 tex : TEXCOORD0;
};

cbuffer PointLightBuffer : register(b1)
{
    PointLight pointLights[MAX_POINT_LIGHTS];
}

cbuffer MaterialBuffer : register(b2)
{
    Material material;
}

cbuffer CameraBuffer : register(b3)
{
    float3 cameraPosition;
    float dummy;
}

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

// 車体下部と屋根に回り込む光の強さ。側面は両者の中間になる。
static const float GROUND_FILL = 0.32f;
static const float SKY_FILL = 0.48f;

// 平行光源の拡散反射と鏡面反射の強さ。
static const float SUN_DIFFUSE = 0.58f;
static const float SUN_SPECULAR = 0.45f;

// 塗装と窓に映る空の強さ。地平線の色から上空の青へ滑らかに変える。
static const float PAINT_REFLECTION = 0.07f;
static const float GLASS_REFLECTION = 0.16f;

float3 SafeNormalize(float3 direction)
{
    return direction * rsqrt(max(dot(direction, direction), 1.0e-8f));
}

// 元の Phong 反射を使用し、光が直接当たる面だけにハイライトを出す。
float PhongHighlight(float3 normal, float3 toLight, float3 toEye, float shininess)
{
    float highlight = 0.0f;
    if (dot(normal, toLight) > 0.0f)
    {
        float3 reflection = reflect(-toLight, normal);
        highlight = pow(saturate(dot(reflection, toEye)), max(shininess, 1.0f));
    }
    return highlight;
}

// 視線を車体の面で反射させ、空が映る部分だけを浅い角度ほど明るくする。
float3 ApplySkyReflection(float3 color, float3 normal, float3 toEye, float paint)
{
    float3 reflection = reflect(-toEye, normal);
    float sky = smoothstep(-0.04f, 0.16f, reflection.y);
    float3 horizon = float3(0.74f, 0.77f, 0.80f);
    float3 zenith = float3(0.22f, 0.42f, 0.72f);
    float3 skyColor = lerp(horizon, zenith, smoothstep(0.0f, 0.65f, reflection.y));

    float gloss = smoothstep(8.0f, 54.0f, material.shininess);
    float strength = lerp(PAINT_REFLECTION * paint, GLASS_REFLECTION, gloss);
    float edge = 1.0f - saturate(abs(dot(normal, toEye)));
    float amount = strength * sky * lerp(0.45f, 1.0f, edge * edge);
    return color + (1.0f - saturate(color)) * skyColor * amount;
}

float4 main(in PS_IN input) : SV_Target
{
    float3 normal = SafeNormalize(input.nrm.xyz);
    float3 toEye = SafeNormalize(cameraPosition - input.worldPos.xyz);

    float4 surface = input.col;
    if (material.textureEnable)
    {
        surface *= g_Texture.Sample(g_SamplerState, input.tex);
    }

    // 間接光も材質色で着色して、暗部にボディのストライプやタイヤの色を残す。
    float3 albedo = surface.rgb * material.diffuse.rgb;
    float skyWeight = saturate(normal.y * 0.5f + 0.5f);
    float fill = lerp(GROUND_FILL, SKY_FILL, skyWeight);
    float3 indirect = albedo * fill;
    float3 sun = 0.0f;
    float3 tint = 1.0f;

    // 光沢が未設定の塗装にも反射を残し、タイヤなどの暗い素材では抑える。
    float paint = smoothstep(0.20f, 0.60f, max(albedo.r, max(albedo.g, albedo.b)));

    if (directionalLight.enable)
    {
        // シーンの環境光が十分に明るい場合は、その明るさを生かす。
        float3 ambient = surface.rgb * material.ambient.rgb * directionalLight.ambient.rgb;
        indirect = max(indirect, ambient);

        float3 toSun = SunDirection();
        float sunFacing = saturate(dot(normal, toSun));
        float highlight = PhongHighlight(normal, toSun, toEye, max(material.shininess, 24.0f));
        float3 specular = max(material.specular.rgb, 0.10f * paint);

        // 地形と同じ日向と日陰の色を使い、影では太陽の反射も弱める。
        float visibility = saturate(ProxyVisibility(input.worldPos.xyz));
        visibility *= CloudVisibility(input.worldPos.xyz, toSun);
        tint = DaylightTint(sunFacing * visibility);
        sun = (albedo * (SUN_DIFFUSE * sunFacing)
             + specular * (SUN_SPECULAR * highlight))
            * directionalLight.diffuse.rgb * visibility;
    }

    // 屋根は空の青、車体下部は砂地からの照り返しを間接光に反映する。
    indirect *= HemisphereTint(skyWeight);

    // 点光源はそれぞれの距離で減衰させる。
    float3 localLighting = 0.0f;
    [unroll]
    for (int i = 0; i < MAX_POINT_LIGHTS; ++i)
    {
        if (!pointLights[i].enable)
        {
            continue;
        }

        float3 offset = pointLights[i].position.xyz - input.worldPos.xyz;
        float distanceToLight = length(offset);
        if (distanceToLight >= pointLights[i].range)
        {
            continue;
        }

        float3 toLight = offset / max(distanceToLight, 0.0001f);
        float facing = saturate(dot(normal, toLight));
        float highlight = PhongHighlight(normal, toLight, toEye, material.shininess);
        float3 factors = float3(1.0f, distanceToLight, distanceToLight * distanceToLight);
        float falloff = 1.0f / max(dot(pointLights[i].attenuation.xyz, factors), 0.0001f);

        localLighting += (albedo * facing + material.specular.rgb * highlight)
                       * pointLights[i].diffuse.rgb * falloff;
    }

    // 点光源とランプの発光色は日差しの補正から外す。
    float3 color = (indirect + sun) * tint;
    color = ApplySkyReflection(color, normal, toEye, paint);
    color += localLighting + material.emission.rgb;
    return float4(color, surface.a * material.diffuse.a);
}
