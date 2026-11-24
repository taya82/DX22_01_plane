Texture2D sceneColor : register(t0);
SamplerState sceneSampler : register(s0);

cbuffer RadialBlurBuffer : register(b0)
{
    float2 viewportSize;
    float blurWidth;
    float padding;
};

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target
{
    // uv は黒帯を除いた画面内の座標。position はテクスチャ全体のピクセル座標。
    float2 radial = uv - float2(0.5, 0.42);
    float edge = smoothstep(0.15, 0.55, length(radial));
    float carMask = (1 - smoothstep(0.10, 0.28, abs(radial.x))) * smoothstep(0.52, 0.70, uv.y);
    float2 offset = radial * viewportSize * (blurWidth * edge * (1 - carMask));

    uint width, height;
    sceneColor.GetDimensions(width, height);
    float2 texel = 1.0 / float2(width, height);
    float4 color = 0;
    [unroll]
    for (int i = 0; i < 8; ++i)
    {
        float2 samplePixel = position.xy - offset * (i / 7.0);
        color += sceneColor.SampleLevel(sceneSampler, samplePixel * texel, 0);
    }
    return color / 8.0;
}
