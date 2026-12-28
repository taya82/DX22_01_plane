cbuffer CameraBuffer : register(b3)
{
    float3 cameraPosition;
    float dummy;
}

static const float WIND_FRONT_SPEED = 16.0f; // 風の強まりが風下へ伝わる速さ（メートル毎秒）。
static const float DUST_SPEED = 3.2f;        // 風下へ流れる速さの基準（メートル毎秒）。

static const float DUST_BACKLIGHT_STRENGTH = 0.62f; // 逆光で砂埃が輝く強さ。ゼロで元の砂色を使う。
static const float3 DUST_BACKLIGHT_COLOR = float3(1.0f, 0.60f, 0.19f);

static const float AIR_DUST_DELAY = 1.5f;      // 地表の砂埃が空中に舞い上がるまでの秒数。
static const float AIR_DUST_STRENGTH = 0.25f;  // 空中の砂煙の最大不透明度。
static const float AIR_GRAIN_STRENGTH = 0.42f; // 光を受けて見える砂粒の強さ。
static const float AIR_DUST_SPACING = 11.0f;   // 風に流される砂埃の層の間隔（メートル）。
static const float AIR_DUST_RANGE = 3.0f * AIR_DUST_SPACING;

// 高い太陽の下でも地平線側に柔らかな逆光を残し、視線が太陽に近づくほど強める。
float3 DustBacklight(float3 direction, float3 toSun)
{
    float sunSide = SunHeadingWeight(direction, toSun);
    float facing = saturate(dot(direction, toSun));
    float scatter = lerp(0.65f * sunSide * sunSide, 1.0f, facing * facing);
    float strength = DUST_BACKLIGHT_STRENGTH * scatter * smoothstep(0.0f, 0.18f, toSun.y);
    return DUST_BACKLIGHT_COLOR * saturate(directionalLight.diffuse.rgb) * strength;
}

// 砂埃が重なった部分だけを明るくし、地平線の霞でも光を残しながら白飛びを抑える。
float3 ApplyDustBacklight(float3 color, float3 backlight, float opacity)
{
    float3 brightness = saturate(color);
    return color + (1.0f - brightness * brightness) * backlight * opacity;
}

// 風下ほど遅く吹き始め、空中の砂埃は地表より少し遅れて立ち上がり、遅れて消える。
float DustWindStrength(float windDistance, float delay)
{
    // 時刻が4096秒から2048秒に戻っても風がつながるよう、2048秒に100回の周期を収める。
    float localTime = trackTiming.x - windDistance / WIND_FRONT_SPEED - delay;
    float cycle = frac(localTime / 2048.0f) * 100.0f;
    uint key = (uint)floor(cycle) * 3u + 1u;

    // 風が穏やかな時間を約6～12秒残し、吹き始めと吹き終わり、強さを周期ごとに変える。
    float start = lerp(0.10f, 0.24f, LatticeValue(key));
    float end = lerp(0.65f, 0.80f, LatticeValue(key + 1u));
    float strength = lerp(0.65f, 1.0f, LatticeValue(key + 2u));
    float phase = saturate((frac(cycle) - start) / (end - start));
    float rise = smoothstep(0.0f, 0.35f, phase);
    float fade = 1.0f - smoothstep(0.60f, 1.0f, phase);
    return strength * rise * fade;
}

// 風と一緒に移動する座標で、横に伸びる砂煙と、その中を舞う細かな砂粒を求める。
float2 SampleAirDust(float2 p, float time)
{
    float swirl = CloudNoise(p * float2(0.24f, 0.52f) + float2(0.18f, -0.12f) * time) - 0.5f;
    float2 uv = p + float2(0.35f, 1.10f) * swirl;
    float cloud = CloudNoise(uv * float2(0.12f, 0.42f) + float2(13, 29));
    float wisp = CloudNoise(uv * float2(0.44f, 1.65f) + float2(-0.16f * time, 7.0f));
    float density = smoothstep(0.38f, 0.82f, 0.64f * cloud + 0.36f * wisp);

    // 砂粒の位置と大きさは区画ごとに固定し、風の渦に合わせて上下に揺らす。
    float2 grid = p / 1.65f + float2(0.0f, 0.28f * swirl);
    uint2 cell = asuint(int2(floor(grid)));
    uint key = cell.x + cell.y * 0x9e3779b9u;
    float2 center = 0.12f + 0.76f * float2(LatticeValue(key), LatticeValue(key + 31u));
    float2 offset = frac(grid) - center;
    float radius = lerp(0.010f, 0.021f, LatticeValue(key + 71u));
    float grain = 1.0f - smoothstep(0.0f, radius * radius, dot(offset, offset));
    return float2(density, grain * lerp(0.42f, 1.0f, density));
}

// 視線と風に流される層の交点を奥へたどる。手前の地形に隠れる層は描かない。
float2 SampleDustLayers(float3 origin, float3 direction, float2 windRay, float limit, float time)
{
    float facing = abs(direction.z);
    float weight = smoothstep(0.45f, 0.85f, facing);
    float2 dust = 0.0f;
    [branch]
    if (weight > 0.0f)
    {
        float side = direction.z > 0.0f ? 1.0f : -1.0f;
        float layer = floor(origin.z / AIR_DUST_SPACING) + (side > 0.0f ? 1.0f : 0.0f);
        [loop]
        for (int i = 0; i < 3; ++i)
        {
            float depth = (layer * AIR_DUST_SPACING - origin.z) / direction.z;
            if (depth >= limit)
                break;

            // 目の前と上空は薄くし、地平線を横切る高さに砂煙を残す。
            float height = direction.y * depth;
            float band = smoothstep(-4.0f, -1.5f, height) * (1.0f - smoothstep(0.6f, 4.5f, height));
            float fade = smoothstep(4.0f, 11.0f, depth) * (1.0f - smoothstep(18.0f, AIR_DUST_RANGE, depth));
            fade *= smoothstep(0.0f, 3.0f, limit - depth);
            fade *= DustWindStrength(windRay.x + windRay.y * depth, AIR_DUST_DELAY);
            [branch]
            if (band * fade > 0.0f)
            {
                float2 p = origin.xy + direction.xy * depth + float2(17, 31) * layer;
                dust += SampleAirDust(p, time) * (band * fade);
            }
            layer += side;
        }
    }
    return dust * weight;
}

// 直交する2組の層を視線の向きに応じて混ぜ、旋回中も砂埃を同じ空間に保つ。
float2 AirDustDensity(float3 direction, float limit, float time)
{
    // どちらの層でも同じ位置に風が届くよう、視点と視線を風向きに投影しておく。
    float2 windRay = float2(dot(cameraPosition, WIND_DIRECTION), dot(direction, WIND_DIRECTION));
    float3 origin = cameraPosition - WIND_DIRECTION * (DUST_SPEED * 0.70f * time);
    float2 dust = SampleDustLayers(origin, direction, windRay, limit, time);
    dust += SampleDustLayers(origin.zyx, direction.zyx, windRay, limit, time);
    return dust;
}

// 空と地形に同じ砂埃を重ねる。
float3 ApplyAirDust(float3 color, float3 direction, float sceneDistance, float3 toSun)
{
    float3 result = color;
    [branch]
    if (directionalLight.enable && sceneDistance > 4.0f && abs(direction.y) < 0.60f)
    {
        float limit = min(sceneDistance, AIR_DUST_RANGE);
        float time = trackTiming.x;
        float2 dust = AirDustDensity(direction, limit, time);

        // 地表の砂埃と同じく、時刻が2048秒に戻る前に次の模様へ切り替える。
        [branch]
        if (time > 4080.0f)
        {
            float2 next = AirDustDensity(direction, limit, time - 2048.0f);
            dust = lerp(dust, next, smoothstep(4080.0f, 4096.0f, time));
        }

        // 薄い砂煙の動きを残し、層が重なるほど不透明度の増加を緩やかにする。
        float fade = 1.0f - smoothstep(0.28f, 0.60f, abs(direction.y));
        float opacity = AIR_DUST_STRENGTH * (1.0f - exp2(-1.4f * dust.x)) * fade;
        float grain = AIR_GRAIN_STRENGTH * saturate(dust.y) * fade;
        result = lerp(color, float3(0.98f, 0.83f, 0.63f), opacity);
        result = lerp(result, float3(0.98f, 0.92f, 0.79f), grain);

        // 砂煙と砂粒を重ねた不透明度に合わせて光を足す。雲の影は視線上の中点で一度だけ調べる。
        float coverage = lerp(opacity, 1.0f, grain);
        float3 backlight = DustBacklight(direction, toSun);
        [branch]
        if (coverage > 0.0f && any(backlight > 0.0f))
        {
            float3 midpoint = cameraPosition + direction * (0.5f * limit);
            float visibility = CloudVisibility(midpoint, toSun);
            result = ApplyDustBacklight(result, backlight, coverage * visibility);
        }
    }
    return result;
}
