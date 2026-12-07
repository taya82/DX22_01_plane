#include "../Common/Common.hlsl"
#include "../Common/ShadowCommon.hlsl"

struct PS_IN
{
    float4 pos : SV_POSITION;
    float4 worldPos : POSITION0;
    float4 nrm : NORMAL0;
    float4 col : COLOR0;
    float2 tex : TEXCOORD0;
};

cbuffer DirectionalLightBuffer : register(b0)
{
    DirectionalLight directionalLight;
}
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

// 塗装や金属の縁に入る、空の映り込みを簡略化したハイライト。
static const float EDGE_REFLECTION = 0.07f;

float3 SafeNormalize(float3 direction)
{
    return direction * rsqrt(max(dot(direction, direction), 1.0e-8f));
}

// 元の Phong 反射を使用し、光が直接当たる面だけにハイライトを出す。
float PhongHighlight(float3 normal, float3 toLight, float3 toEye, float shininess)
{
    if (dot(normal, toLight) <= 0.0f)
    {
        return 0.0f;
    }

    float3 reflection = reflect(-toLight, normal);
    return pow(saturate(dot(reflection, toEye)), max(shininess, 1.0f));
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

    if (directionalLight.enable)
    {
        // シーンの環境光が十分に明るい場合は、その明るさを生かす。
        float3 ambient = surface.rgb * material.ambient.rgb * directionalLight.ambient.rgb;
        indirect = max(indirect, ambient);

        float3 toSun = SafeNormalize(-directionalLight.direction.xyz);
        float sunFacing = saturate(dot(normal, toSun));
        float highlight = PhongHighlight(normal, toSun, toEye, material.shininess);

        // 影は太陽からの直接光だけを遮る。間接光には掛けない。
        float visibility = saturate(ProxyVisibility(input.worldPos.xyz));
        sun = (albedo * (SUN_DIFFUSE * sunFacing)
             + material.specular.rgb * (SUN_SPECULAR * highlight))
            * directionalLight.diffuse.rgb * visibility;
    }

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

    // 空側を向いた縁だけを弱く光らせる。光沢のない材質では加算されない。
    float edge = 1.0f - saturate(abs(dot(normal, toEye)));
    float3 edgeLight = material.specular.rgb * (EDGE_REFLECTION * edge * edge * edge * skyWeight);

    float3 color = indirect + sun + localLighting + edgeLight + material.emission.rgb;
    return float4(color, surface.a * material.diffuse.a);
}
