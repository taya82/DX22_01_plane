#include "../Common/Common.hlsl"

struct VS_IN
{
    float3 pos : POSITION0;
    float3 nrm : NORMAL0;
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

cbuffer DirectionalLightBuffer : register(b3)
{
    DirectionalLight directionalLight;
}
cbuffer PointLightBuffer : register(b4)
{
    PointLight pointLights[MAX_POINT_LIGHTS];
}

cbuffer MaterialBuffer : register(b5)
{
    Material material;
}

cbuffer CameraBuffer : register(b6)
{
    float3 cameraPosition;
    float dummy;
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

    // --- グローシェーディング ---
    float3 worldPos = mul(float4(input.pos, 1.0f), world).xyz;
    float3 N = normalize(mul(input.nrm, (float3x3) world));
    float3 V = normalize(cameraPosition - worldPos);

    float3 ambient = float3(0, 0, 0);
    float3 diffuse = float3(0, 0, 0);
    float3 specular = float3(0, 0, 0);

    // --- 光の計算---

    // --------------------------------------------------
    // 平行光源
    // --------------------------------------------------

    if (directionalLight.enable)
    {
        float3 L = normalize(-directionalLight.direction.xyz);

        // 環境光
        ambient = directionalLight.ambient.rgb * material.ambient.rgb;

        // 拡散反射
        float diffuseFactor = saturate(dot(N, L));
        diffuse = diffuseFactor * directionalLight.diffuse.rgb * material.diffuse.rgb;

        // 鏡面反射
        if (diffuseFactor > 0.0f)
        {
            float3 R = reflect(-L, N);
            float safeShiness = max(material.shininess, 1.0f);
            float specFactor = pow(saturate(dot(V, R)), safeShiness);
            specular = specFactor * material.specular.rgb * directionalLight.diffuse.rgb;
        }
    }

    // --------------------------------------------------
    // 点光源
    // --------------------------------------------------

    float3 diffuse_point = float3(0, 0, 0);
    float3 specular_point = float3(0, 0, 0);

    [unroll]
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        if (!pointLights[i].enable)
            continue;

        float3 lightVec = pointLights[i].position.xyz - worldPos;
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

            // 鏡面反射
            float3 specColor_pt = float3(0, 0, 0);
            if (diffFactor_pt > 0.0f)
            {
                float3 R_pt = reflect(-L_pt, N);
                float safeShiness = max(material.shininess, 1.0f);
                float specFactor = pow(saturate(dot(V, R_pt)), safeShiness);
                specColor_pt = specFactor * material.specular.rgb * pointLights[i].diffuse.rgb;
            }

            // 各ライトの結果を加算
            diffuse_point += diffColor_pt * att;
            specular_point += specColor_pt * att;
        }
    }

    // --- 最終合成 ---
    float3 totalDiffuse = diffuse + diffuse_point;
    float3 totalSpecular = specular + specular_point;
    float3 litColor = (ambient + totalDiffuse) * input.col.rgb + totalSpecular + material.emission.rgb;

    output.col = float4(litColor, input.col.a * material.diffuse.a);

    return output;
}
