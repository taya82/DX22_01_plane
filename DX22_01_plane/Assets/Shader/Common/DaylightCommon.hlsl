cbuffer DirectionalLightBuffer : register(b0)
{
    DirectionalLight directionalLight;
}

// 雲とその影、砂埃を停車中も動かすため、タイヤ跡と同じシミュレーション時刻を使う。
cbuffer TireTrackBuffer : register(b6)
{
    float4 trackLayout; // 順に、1メートル当たりのテクセル数、区画の一辺のテクセル数、記録中の区画数、未使用。
    float4 trackTiming; // 順に、現在のシミュレーション時刻、跡が薄れ始めるまでの秒数、消えるまでの秒数、トレッド一段の間隔（メートル）。
    float4 trackBounds; // 記録区画を囲むテクセル座標の下限と上限。
};

// 空からの青い光と砂地からの暖かい照り返し。強さをゼロにすると元の環境光を使う。
static const float HEMISPHERE_STRENGTH = 0.65f;
static const float3 SKY_LIGHT_TINT = float3(0.80f, 0.94f, 1.16f);
static const float3 GROUND_LIGHT_TINT = float3(1.18f, 0.90f, 0.64f);
static const float DAYLIGHT_CONTRAST = 0.10f; // 日なたと日陰の明暗差を強める割合。

// 砂紋、砂埃、上空の雲で風向きをそろえる。
static const float3 WIND_DIRECTION = float3(0.80f, 0.0f, 0.60f);
static const float3 WIND_ACROSS = float3(-WIND_DIRECTION.z, 0.0f, WIND_DIRECTION.x);

// 空の雲と地上の影は、同じ高さにある雲の層を参照する。
#define ENABLE_CLOUD_SHADOWS 1
static const float CLOUD_HEIGHT = 1100.0f; // 雲の層の標高（メートル）。
static const float CLOUD_SPACING = 520.0f; // 雲の大きな模様の格子間隔（メートル）。
static const uint CLOUD_PERIOD = 32u;      // 雲の模様が一周する格子数（2のべき乗）。
static const float CLOUD_SHADOW_STRENGTH = 0.20f;

float2 WindCoordinates(float3 position)
{
    return float2(dot(position, WIND_DIRECTION), dot(position, WIND_ACROSS));
}

// 光の進行方向を反転し、地上から太陽を見上げる向きにする。
float3 SunDirection()
{
    float3 direction = -directionalLight.direction.xyz;
    return directionalLight.enable ? direction * rsqrt(max(dot(direction, direction), 1.0e-8f)) : 0.0f;
}

// 地平線の霞と砂埃に同じ方角から光を当てる。太陽が真上に近づくほど方角による差を弱める。
float SunHeadingWeight(float3 direction, float3 toSun)
{
    float2 sunHeading = toSun.xz * rsqrt(max(dot(toSun.xz, toSun.xz), 0.04f));
    return saturate(dot(direction.xz, sunHeading));
}

float3 HemisphereTint(float skyWeight)
{
    float3 tint = lerp(GROUND_LIGHT_TINT, SKY_LIGHT_TINT, skyWeight);
    return lerp(float3(1.0f, 1.0f, 1.0f), tint, HEMISPHERE_STRENGTH);
}

// 日なたは少し暖かくし、日陰は空からの青い光を残して暗くする。
float3 DaylightTint(float directLight)
{
    float sunlit = smoothstep(0.12f, 0.85f, directLight);
    float3 shade = float3(-1.0f, -0.80f, -0.45f);
    float3 light = float3(0.45f, 0.26f, 0.05f);
    return 1.0f + DAYLIGHT_CONTRAST * lerp(shade, light, sunlit);
}

float LatticeValue(uint key)
{
    key ^= key >> 16;
    key *= 0x7feb352du;
    key ^= key >> 15;
    key *= 0x846ca68bu;
    key ^= key >> 16;
    return float(key >> 8) * (1.0f / 16777216.0f);
}

// 格子の4頂点を補間する。隣の頂点も同じ周期で折り返し、模様の継ぎ目をなくす。
float CloudNoise(float2 p, uint wrapMask)
{
    uint2 cell = asuint(int2(floor(p)));
    uint2 next = (cell + 1u) & wrapMask;
    cell &= wrapMask;
    const uint stride = 0x9e3779b9u;
    float2 f = frac(p);
    float2 t = f * f * (3.0f - 2.0f * f);
    float row0 = lerp(LatticeValue(cell.x + cell.y * stride), LatticeValue(next.x + cell.y * stride), t.x);
    float row1 = lerp(LatticeValue(cell.x + next.y * stride), LatticeValue(next.x + next.y * stride), t.x);
    return lerp(row0, row1, t.y);
}

// 砂埃には雲の周期を適用せず、元の格子座標をそのまま使う。
float CloudNoise(float2 p)
{
    return CloudNoise(p, 0xffffffffu);
}

// 視線や日差しが雲の層と平行に近づくほど、遠くの雲を薄くする。
float CloudLayerFade(float3 origin, float3 direction)
{
    float horizon = smoothstep(0.055f, 0.18f, direction.y);
    return horizon * (1.0f - smoothstep(CLOUD_HEIGHT - 50.0f, CLOUD_HEIGHT, origin.y));
}

// 空では視線、地上では太陽の方向に沿って雲の層との交点を求める。
float2 CloudUV(float3 origin, float3 direction)
{
    float distanceToCloud = (CLOUD_HEIGHT - origin.y) / max(direction.y, 0.05f);
    float2 uv = WindCoordinates(origin + direction * distanceToCloud) / CLOUD_SPACING;

    // 時刻が4096秒から2048秒に戻っても雲と影が飛ばないよう、2048秒で模様を一周させる。
    uv.x -= trackTiming.x * (float(CLOUD_PERIOD) / 2048.0f);
    return uv + float2(5.0f, 9.0f);
}

// 大きさと向きが異なる模様を重ね、濃い部分だけを小さな雲のまとまりとして残す。
float CloudCover(float2 uv)
{
    const uint wrapMask = CLOUD_PERIOD - 1u;
    float2 detail = float2(2.0f * uv.x - uv.y, uv.x + 2.0f * uv.y);
    float2 edge = float2(3.0f * uv.x + 4.0f * uv.y, 3.0f * uv.y - 4.0f * uv.x);
    float density = 0.56f * CloudNoise(uv, wrapMask)
                  + 0.30f * CloudNoise(detail + float2(17, 11), wrapMask)
                  + 0.14f * CloudNoise(edge + float2(7, 19), wrapMask);
    return smoothstep(0.61f, 0.755f, density);
}

// 雲の真下から太陽の傾きに応じて影をずらし、雲の縁では日差しを徐々に戻す。
float CloudVisibility(float3 worldPosition, float3 toSun)
{
#if ENABLE_CLOUD_SHADOWS
    float cover = CloudCover(CloudUV(worldPosition, toSun));
    return 1.0f - CLOUD_SHADOW_STRENGTH * cover * CloudLayerFade(worldPosition, toSun);
#else
    return 1.0f;
#endif
}
