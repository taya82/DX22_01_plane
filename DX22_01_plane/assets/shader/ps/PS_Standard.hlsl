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

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in PS_IN input) : SV_Target
{
    float3 N = normalize(input.nrm.xyz);

    // --- テクスチャと頂点カラーの取得 ---
    float4 textureColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
    if (material.textureEnable)
    {
        textureColor = g_Texture.Sample(g_SamplerState, input.tex);
    }

    float4 baseColor = textureColor * input.col;

    // --- 光の計算---

    // --------------------------------------------------
    // 平行光源
    // --------------------------------------------------

    float3 ambient = float3(0, 0, 0);
    float3 diffuse = float3(0, 0, 0);

    if (directionalLight.enable)
    {
        float3 L = normalize(-directionalLight.direction.xyz);

        // 環境光
        ambient = directionalLight.ambient.rgb * material.ambient.rgb;

        // 拡散反射
        float diffuseFactor = saturate(dot(N, L));
        diffuse = diffuseFactor * directionalLight.diffuse.rgb * material.diffuse.rgb;
    }

    // --------------------------------------------------
    // 点光源
    // --------------------------------------------------
    
    float3 diffuse_point = float3(0, 0, 0);

    [unroll]
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        if (!pointLights[i].enable)
            continue;

        float3 lightVec = pointLights[i].position.xyz - input.worldPos.xyz;
        float d = length(lightVec);

        if (d < pointLights[i].range)
        {
            float3 L_pt = normalize(lightVec);

            // 距離減衰
            float denom = pointLights[i].attenuation.x
                        + pointLights[i].attenuation.y * d
                        + pointLights[i].attenuation.z * (d * d);
            float att = 1.0f / max(denom, 0.0001f);

            // 拡散反射
            float diffFactor_pt = saturate(dot(N, L_pt));
            float3 diffColor_pt = diffFactor_pt * pointLights[i].diffuse.rgb * material.diffuse.rgb;

            diffuse_point += diffColor_pt * att;
        }
    }

    // --- 最終合成 ---
    float3 totalDiffuse = diffuse + diffuse_point;

    float4 finalColor;
    finalColor.rgb = (ambient + totalDiffuse) * baseColor.rgb + material.emission.rgb;
    finalColor.a = baseColor.a * material.diffuse.a;
    finalColor.rgb = (finalColor.rgb - material.emission.rgb) * ProxyVisibility(input.worldPos.xyz) + material.emission.rgb;

    return finalColor;
}
