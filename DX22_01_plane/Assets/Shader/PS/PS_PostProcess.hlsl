Texture2D sceneColor : register(t0);
SamplerState sceneSampler : register(s0);

cbuffer PostProcessBuffer : register(b0)
{
    float2 viewportSize;
    float blurWidth;
    float bloomEnabled;
};

static const float BLOOM_STRENGTH = 0.10f;    // 明るい部分から周囲ににじむ光の強さ。
static const float BLOOM_RADIUS = 3.5f;        // 画面の高さが1080ピクセルのときの半径。
static const float VIGNETTE_STRENGTH = 0.2f; // 画面の四隅で明るさを落とす最大の割合。

// 車体付近を避け、画面の外側ほど中心に向かって長くサンプリングする。
float4 ApplyRadialBlur(float4 color, float2 position, float2 uv, float2 texel)
{
    // uv は黒帯を除いた画面内の座標。position はテクスチャ全体のピクセル座標。
    float2 radial = uv - float2(0.5f, 0.42f);
    float edge = smoothstep(0.15f, 0.55f, length(radial));
    float carMask = (1.0f - smoothstep(0.10f, 0.28f, abs(radial.x))) * smoothstep(0.52f, 0.70f, uv.y);
    float2 offset = radial * viewportSize * (blurWidth * edge * (1.0f - carMask));

    // 元の色を1点目として、合計8点の色を平均する。
    [unroll]
    for (int i = 1; i < 8; ++i)
    {
        float2 samplePixel = position - offset * (i / 7.0f);
        color += sceneColor.SampleLevel(sceneSampler, samplePixel * texel, 0);
    }
    return color / 8.0f;
}

// 黒帯や画面の反対側を拾わないようにし、明るい部分の色だけを取り出す。
float3 SampleBloom(float2 uv, float2 margin)
{
    float3 color = sceneColor.SampleLevel(sceneSampler, clamp(uv, margin, 1.0f - margin), 0).rgb;
    float luminance = dot(color, float3(0.2126f, 0.7152f, 0.0722f));
    return color * smoothstep(0.72f, 0.96f, luminance);
}

// 近くの4点を強く、少し離れた4点を弱く混ぜ、元の輪郭を残して光だけを広げる。
float3 ApplyBloom(float3 color, float2 uv, float2 texel)
{
    float2 margin = 0.5f * (1.0f - viewportSize * texel) + texel;
    float2 radius = texel * (BLOOM_RADIUS * viewportSize.y / 1080.0f);
    float2 inner = radius * 0.30f;
    float3 innerLight = SampleBloom(uv + inner, margin)
                      + SampleBloom(uv - inner, margin)
                      + SampleBloom(uv + float2(inner.x, -inner.y), margin)
                      + SampleBloom(uv + float2(-inner.x, inner.y), margin);
    float3 outerLight = SampleBloom(uv + float2(radius.x, 0.0f), margin)
                      + SampleBloom(uv - float2(radius.x, 0.0f), margin)
                      + SampleBloom(uv + float2(0.0f, radius.y), margin)
                      + SampleBloom(uv - float2(0.0f, radius.y), margin);
    float3 bloom = (2.0f * innerLight + outerLight) / 12.0f;
    return color + (1.0f - color) * bloom * BLOOM_STRENGTH;
}

// 黒帯を除いた画面の中央は明るさを保ち、四隅に向かって緩やかに暗くする。
float3 ApplyVignette(float3 color, float2 uv)
{
    float2 offset = uv * 2.0f - 1.0f;
    float vignette = smoothstep(0.70f, 2.0f, dot(offset, offset));
    return color * (1.0f - VIGNETTE_STRENGTH * vignette);
}

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target
{
    uint width, height;
    sceneColor.GetDimensions(width, height);
    float2 texel = 1.0f / float2(width, height);
    float2 sceneUV = position.xy * texel;
    float4 color = sceneColor.SampleLevel(sceneSampler, sceneUV, 0);

    // 停車中もブルームは残し、速度によるブラーの追加サンプリングだけを省く。
    [branch]
    if (blurWidth > 0.0f)
    {
        color = ApplyRadialBlur(color, position.xy, uv, texel);
    }

    [branch]
    if (bloomEnabled > 0.0f)
    {
        color.rgb = ApplyBloom(color.rgb, sceneUV, texel);
    }

    color.rgb = ApplyVignette(color.rgb, uv);
    return color;
}
