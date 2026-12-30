#include "../Common/Common.hlsl"
#include "../Common/DaylightCommon.hlsl"
#include "../Common/DustCommon.hlsl"
#include "../Common/FogCommon.hlsl"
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

Texture2DArray<uint> tireTracks : register(t2);
Texture1D<int4> trackDirectory : register(t3);
Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

// 地形は上方向をＹ軸とし、ワールド座標の1単位を約1メートルとして扱う。
// 細部の強さをゼロにすると、砂や岩による明暗と法線の補正がなくなる。
static const float DETAIL_AMOUNT = 1.0f;
static const float DETAIL_SCALE = 1.0f;       // 大きくすると地形表面の模様が全体に広がる。

static const float GRAIN_SIZE = 0.075f;       // 標準倍率での砂粒の格子間隔。
static const float GRAIN_CONTRAST = 0.08f;    // 砂粒による明暗の強さ。
static const float GRAIN_SLOPE = 0.07f;       // 砂粒による法線の傾き。

static const float RIPPLE_SPACING = 0.65f;    // 隣り合う砂紋の頂の平均間隔。
static const float RIPPLE_STRENGTH = 0.32f;

static const float ROCK_STRENGTH = 0.85f;
static const float CLIFF_WEATHERING_SIZE = 4.6f;
static const float OUTCROP_SIZE = 9.0f;      // 岩肌に現れる割れ目の大きさ。
static const float ROCK_ATLAS_SPAN = 1450.0f; // 岩肌に投影する元画像の一辺に対応する距離。

// 砂岩の基準色は、元画像の一定の位置から取得する。
static const float2 CLIFF_TINT_UV = float2(0.64f, 0.56f);

// 風で堆積した砂の見え方を調整する。
static const float DEPOSIT_SIZE = 3.2f;      // 風向きと直交する方向の堆積模様の幅。
static const float DEPOSIT_STRENGTH = 0.75f; // 堆積による明暗と起伏の強さ。
static const float SAND_BASE_SMOOTH = 0.72f;

// 車速に関係なく地表を流れる砂埃。強さをゼロにすると無効になる。
static const float DUST_STRENGTH = 0.30f;     // 砂埃の最大不透明度。
static const float DUST_GUST_WIDTH = 13.0f;   // 風向きと直交する方向の砂煙の幅（メートル）。
static const float DUST_STREAK_WIDTH = 1.85f; // 地表を流れる砂の筋の幅（メートル）。
static const float3 DUST_COLOR = float3(1.0f, 0.86f, 0.66f);

// 格子の8頂点を補間する。戻り値の先頭3成分は位置に対する勾配、最後の成分はノイズの値。
float4 TerrainNoise(float3 p)
{
    uint3 cell = asuint(int3(floor(p)));
    const uint strideY = 0x9e3779b9u;
    const uint strideZ = 0x85ebca6bu;
    uint key = cell.x + cell.y * strideY + cell.z * strideZ;
    float4 left = float4(LatticeValue(key), LatticeValue(key + strideY),
                         LatticeValue(key + strideZ), LatticeValue(key + strideY + strideZ));
    uint next = key + 1u;
    float4 right = float4(LatticeValue(next), LatticeValue(next + strideY),
                          LatticeValue(next + strideZ), LatticeValue(next + strideY + strideZ));

    float3 f = frac(p);
    float3 t = f * f * (3.0f - 2.0f * f);
    float3 dt = 6.0f * f * (1.0f - f);
    float4 xRows = lerp(left, right, t.x);
    float2 yRows = lerp(xRows.xz, xRows.yw, t.y);
    float4 xSlopes = right - left;
    float2 dxRows = lerp(xSlopes.xz, xSlopes.yw, t.y);
    float3 gradient = float3(lerp(dxRows.x, dxRows.y, t.z),
                             lerp(xRows.y - xRows.x, xRows.w - xRows.z, t.z),
                             yRows.y - yRows.x) * dt;
    return float4(gradient, lerp(yRows.x, yRows.y, t.z));
}

// 模様の間隔が画面上で2ピクセルに近づくにつれて細部を弱め、ちらつきを抑える。
float VisibleDetail(float cellsPerPixel)
{
    return 1.0f - smoothstep(0.16f, 0.50f, cellsPerPixel);
}

// 画面の縦横に1ピクセル移動したときの位相変化から、筋模様の見えやすさを求める。
float BandVisibility(float3 phaseGradient, float3 pixelX, float3 pixelY)
{
    return VisibleDetail(abs(dot(phaseGradient, pixelX)) + abs(dot(phaseGradient, pixelY)));
}

// 砂粒の格子を単位として位置を指定する。先頭3成分に傾き、最後の成分に明暗の増減を返す。
float4 SampleGrain(float3 positionInCells)
{
    const float2 axisX = float2(0.60f, 0.80f);
    const float2 axisZ = float2(-0.80f, 0.60f);
    float3 rotated = float3(dot(positionInCells.xz, axisX), positionInCells.y,
                            dot(positionInCells.xz, axisZ));
    float4 grain = TerrainNoise(rotated + float3(13, 29, 7));
    float2 slopeXZ = grain.x * axisX + grain.z * axisZ;
    return float4(slopeXZ.x, grain.y, slopeXZ.y, 2.0f * grain.w - 1.0f);
}

// 岩の模様が座標軸に沿って並ばないよう、斜めの座標系でノイズを取り、勾配を元の向きに戻す。
float4 SampleRockField(float3 p)
{
    const float3 axisU = float3(-2,  2,  1) / 3.0f;
    const float3 axisV = float3( 1,  2, -2) / 3.0f;
    const float3 axisW = float3(-2, -1, -2) / 3.0f;
    float3 q = float3(dot(p, axisU), dot(p, axisV), dot(p, axisW));
    float4 n = TerrainNoise(q + float3(23, 47, 71));
    return float4(n.x * axisU + n.y * axisV + n.z * axisW, n.w);
}

// 風に沿う方向と横切る方向で砂の堆積を調べ、勾配をワールド座標に戻す。
float4 SampleSandBed(float2 uv, float3 alongGradient, float3 acrossGradient)
{
    float4 bed = TerrainNoise(float3(uv, 17.36f));
    return float4(bed.x * alongGradient + bed.y * acrossGradient, bed.w);
}

// 区画一覧はワールド座標のＸ、Ｚの順に整列している。二分探索で跡を格納した配列の層を探す。
int TrackSlice(int2 tile)
{
    uint lo = 0u, hi = (uint)trackLayout.z;
    [loop]
    while (lo < hi)
    {
        uint mid = lo + ((hi - lo) >> 1u);
        int3 entry = trackDirectory.Load(int2(mid, 0)).xyz;
        if (all(entry.xy == tile))
            return entry.z;
        if (entry.x < tile.x || (entry.x == tile.x && entry.y < tile.y))
            lo = mid + 1u;
        else
            hi = mid;
    }
    return -1;
}

float TrackDepth(int slice, int2 local)
{
    float depth = 0.0f;
    if (slice >= 0)
    {
        // 上位24ビットから記録時刻を復元する。下位8ビットは押し跡の深さ。
        uint packed = tireTracks.Load(int4(local, slice, 0));
        float age = trackTiming.x - asfloat(packed & 0xffffff00u);
        float fade = 1.0f - smoothstep(trackTiming.y, trackTiming.z, age);
        depth = (packed & 255u) * (fade / 255.0f);
    }
    return depth;
}

// 各テクセルの経過時間を反映してから補間し、新しい跡の隣にある古い跡も元の時刻どおりに薄くする。
// 戻り値の第1成分は深さ、第2・第3成分はテクセル座標での深さの勾配。勾配は溝の陰影に使う。
float3 SampleTracks(float2 worldXZ)
{
    float2 pixel = worldXZ * trackLayout.x - 0.5f;
    int2 tile = (int2)floor(pixel / trackLayout.y);
    int size = (int)trackLayout.y;
    int2 local = (int2)floor(pixel) - tile * size;
    bool crossX = local.x + 1 == size, crossZ = local.y + 1 == size;
    int slice = TrackSlice(tile);
    float3 result = 0.0f;
    if (slice >= 0 || crossX || crossZ)
    {
        // 区画の端では、補間に必要な隣のテクセルを隣接区画から読む。
        int sx = slice, sz = slice, sxz = slice;
        if (crossX)
            sx = TrackSlice(tile + int2(1, 0));
        if (crossZ)
            sz = TrackSlice(tile + int2(0, 1));
        if (crossX && crossZ)
            sxz = TrackSlice(tile + int2(1, 1));
        else
            sxz = crossX ? sx : sz;

        int2 next = int2(crossX ? 0 : local.x + 1, crossZ ? 0 : local.y + 1);
        float a = TrackDepth(slice, local);
        float b = TrackDepth(sx, int2(next.x, local.y));
        float c = TrackDepth(sz, int2(local.x, next.y));
        float d = TrackDepth(sxz, next);
        float2 f = frac(pixel);
        result = float3(lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y),
                        lerp(b - a, d - c, f.y), lerp(c - a, d - b, f.x));
    }
    return result;
}

void ApplyDesertDetail(
    float3 worldPos,
    inout float3 normal,
    out float colorScale,
    out float cliffWeight)
{
    const float tau = 6.2831853f;
    float3 p = worldPos / max(DETAIL_SCALE, 0.001f);
    float3 pixelX = ddx(p);
    float3 pixelY = ddy(p);
    float footprint = max(length(pixelX), length(pixelY));

    float4 drift = TerrainNoise(p / 6.0f);
    float driftWeight = VisibleDetail(footprint / 6.0f);
    float driftValue = (drift.w - 0.5f) * driftWeight;
    float3 driftGradient = drift.xyz * (driftWeight / 6.0f);

    // 地形法線の上向き成分を基に、平地の砂から斜面の露岩へ滑らかに切り替える。
    float rock = 1.0f - smoothstep(0.57f, 0.88f, normal.y + 0.10f * driftValue);
    float sand = 1.0f - rock;

    // 跡の深さで砂の明暗を変え、深さの勾配で溝の縁に傾きを付ける。
    float track = 0.0f;
    float2 trackSlope = 0.0f;
    // 隣のテクセルを読む補間分を含めても跡がない領域では、区画の二分探索を省略する。
    float2 trackPixel = worldPos.xz * trackLayout.x - 0.5f;
    [branch]
    if (trackLayout.z > 0 && sand > 0 && all(trackPixel >= trackBounds.xy - 1.0f) && all(trackPixel < trackBounds.zw))
    {
        float3 imprint = SampleTracks(worldPos.xz);
        track = sand * imprint.x;
        trackSlope = -imprint.yz * (0.035f * trackLayout.x * sand)
                   * VisibleDetail(footprint * DETAIL_SCALE / trackTiming.w);
    }

    // 同じノイズで砂紋の頂をゆがめ、露出した岩にも風化による細かな変化を付ける。
    float stoneWeight = VisibleDetail(footprint / 0.70f);
    float4 stone = 0.0f;
    [branch]
    if (stoneWeight > 0.0f)
        stone = TerrainNoise(p / 0.70f + float3(3, 41, 19));
    float stoneValue = (2.0f * stone.w - 1.0f) * stoneWeight;
    float3 stoneGradient = stone.xyz * (2.0f * stoneWeight / 0.70f);

    // 風向きに沿って砂紋を作る。倍の周波数の波を重ねて、頂の片側を鋭くする。
    const float3 wind = WIND_DIRECTION;
    float rippleFrequency = rcp(max(RIPPLE_SPACING, 0.001f));
    float ripplePhase = dot(p, wind) * rippleFrequency + 1.75f * driftValue + 0.10f * stoneValue;
    float3 rippleGradient = wind * rippleFrequency + 1.75f * driftGradient + 0.10f * stoneGradient;
    float rippleAngle = tau * frac(ripplePhase);

    float fundamental = BandVisibility(rippleGradient, pixelX, pixelY);
    float harmonic = BandVisibility(2.0f * rippleGradient, pixelX, pixelY);
    float ripple = sin(rippleAngle) * fundamental + 0.18f * sin(2.0f * rippleAngle) * harmonic;
    float rippleSlope = cos(rippleAngle) * fundamental + 0.36f * cos(2.0f * rippleAngle) * harmonic;
    float rippleAmount = sand * RIPPLE_STRENGTH
                       * lerp(0.18f, 1.0f, smoothstep(-0.35f, 0.28f, driftValue));

    // 砂粒をワールド座標に固定し、車の足元から遠景まで地続きの模様にする。
    float4 grain = SampleGrain(p / GRAIN_SIZE);

    // 凹凸を加える前の斜面角度で堆積量を決める。20度までは最大、35度以上ではゼロになる。
    float depositCover = sand * smoothstep(0.819152f, 0.939693f, normal.y);
    float sandBedTone = 0.0f;
    float3 sandBedSlope = float3(0, 0, 0);
    if (depositCover > 0.0f)
    {
        const float3 crosswind = WIND_ACROSS;
        float2 windPos = float2(dot(p, wind), dot(p, crosswind));
        float2 bedFrequency = float2(0.48f, 1.0f) / DEPOSIT_SIZE;
        float2 bedUV = windPos * bedFrequency + float2(23, 7) + float2(0.24f, 0.85f) * driftValue;
        float4 bed = SampleSandBed(
            bedUV,
            wind * bedFrequency.x + 0.24f * driftGradient,
            crosswind * bedFrequency.y + 0.85f * driftGradient);

        // 砂の堆積を風に沿って細長くし、風下側の斜面でやや厚くする。
        float lee = dot(normal, wind);
        float coverT = saturate((bed.w + 0.16f * lee - 0.28f) / 0.48f);
        float cover = coverT * coverT * (3.0f - 2.0f * coverT);
        float coverDerivative = (6.0f / 0.48f) * coverT * (1.0f - coverT);
        float3 coverGradient = coverDerivative * bed.xyz;
        float bedVisibility = VisibleDetail(footprint * bedFrequency.y);

        // 風で削られた浅い溝を作り、周囲の砂が厚い場所では溝を弱める。
        float2 scourFrequency = float2(0.80f, 3.2f) / DEPOSIT_SIZE;
        float2 scourUV = windPos * scourFrequency + float2(61, 43);
        scourUV.y += 1.3f * bed.w + 0.8f * driftValue;
        float3 scourAcross = crosswind * scourFrequency.y + 1.3f * bed.xyz + 0.8f * driftGradient;
        float4 scour = SampleSandBed(scourUV, wind * scourFrequency.x, scourAcross);
        float grooveT = saturate((0.48f - scour.w) / 0.30f);
        float groove = grooveT * grooveT * (3.0f - 2.0f * grooveT);
        float3 grooveGradient = (-6.0f / 0.30f) * grooveT * (1.0f - grooveT) * scour.xyz;
        float scourVisibility = min(BandVisibility(scourAcross, pixelX, pixelY),
                                    BandVisibility(wind * scourFrequency.x, pixelX, pixelY));
        float exposed = 1.0f - cover;
        float bedWeight = depositCover * DEPOSIT_STRENGTH;
        sandBedTone = bedWeight * bedVisibility * (0.16f * (cover - 0.5f)
                    - 0.095f * groove * exposed * scourVisibility);
        sandBedSlope = bedWeight * bedVisibility * (0.20f * coverGradient
                     - 0.05f * scourVisibility * (exposed * grooveGradient - groove * coverGradient));

        // 砂が厚い場所には細かな砂紋を残し、硬い地面が出た場所には小石の起伏を加える。
        rippleAmount *= lerp(1.0f, 0.12f + 0.70f * cover, saturate(bedWeight) * bedVisibility);
        float hardpan = bedWeight * smoothstep(0.18f, 0.88f, exposed);
        float chipWeight = hardpan * VisibleDetail(footprint / 0.24f);
        float4 chips = 0.0f;
        [branch]
        if (chipWeight > 0.0f)
            chips = TerrainNoise(p / 0.24f + float3(57, 31, 9));
        float pebbleT = saturate((chips.w - 0.50f) / 0.34f);
        float pebbles = pebbleT * pebbleT * (3.0f - 2.0f * pebbleT);
        sandBedTone += 0.14f * hardpan * stoneValue + 0.20f * chipWeight * (pebbles - 0.18f);
        sandBedSlope += 0.18f * hardpan * stoneWeight * stone.xyz
                      + 0.12f * chipWeight * (6.0f / 0.34f) * pebbleT * (1.0f - pebbleT) * chips.xyz;
    }

    // 斜面で上面投影の模様が引き伸ばされるのを抑えるため、側面の岩色を混ぜる。
    float exposedRock = 1.0f - smoothstep(0.754710f, 0.939693f, normal.y); // 傾斜が20度から41度になるにつれて露岩の割合が増える。
    float rockCover = max(rock, exposedRock);
    cliffWeight = rockCover * saturate(DETAIL_AMOUNT);
    float rockAmount = rockCover * ROCK_STRENGTH;

    // 岩塊、風化、細かな欠けを異なる大きさで重ねる。
    float rockTone = 0.0f;
    float3 rockSlope = float3(0, 0, 0);
    if (rockAmount > 0.0f)
    {
        float4 blocks = TerrainNoise(p / 19.0f + float3(43, 12, 37));
        float blockWeight = VisibleDetail(footprint / 19.0f);
        const float3 bend = float3(0.80f, -0.60f, 0.45f);
        float4 worn = SampleRockField(p / CLIFF_WEATHERING_SIZE + bend * driftValue);
        float wornWeight = VisibleDetail(footprint / CLIFF_WEATHERING_SIZE);
        float3 wornSlope = worn.xyz + CLIFF_WEATHERING_SIZE * dot(worn.xyz, bend) * driftGradient;

        const float chipSize = 0.70f;
        float4 flecks = SampleRockField(p / chipSize + bend * (1.6f * worn.w));
        float3 fleckSlope = flecks.xyz + (1.6f * chipSize / CLIFF_WEATHERING_SIZE)
                                       * dot(flecks.xyz, bend) * wornSlope;

        // 縦方向にやや圧縮した岩塊を重ね、岩壁に短く途切れる段差を作る。
        // 高さを含むワールド座標で模様を決めるため、地形のテクスチャ座標の継ぎ目に依存しない。
        const float3 scale = float3(1.0f, 1.65f, 1.0f) / OUTCROP_SIZE;
        float4 ledge = SampleRockField(p * scale + bend * (0.95f * blocks.w) + float3(9, 11, 37));
        float3 ledgeGradient = ledge.xyz * scale + dot(ledge.xyz, bend) * (0.95f / 19.0f) * blocks.xyz;
        float fault = ledge.w - 0.49f + 0.17f * (worn.w - 0.5f) * wornWeight;
        float3 faultGradient = ledgeGradient + (0.17f / CLIFF_WEATHERING_SIZE) * wornSlope * wornWeight;
        float pixelSpan = abs(dot(faultGradient, pixelX)) + abs(dot(faultGradient, pixelY));
        float width = 0.07f + pixelSpan;
        float lipT = saturate(0.5f + 0.5f * fault / width);
        float lip = lipT * lipT * (3.0f - 2.0f * lipT);
        float lipDerivative = 3.0f * lipT * (1.0f - lipT) / width;
        float ledgeWeight = VisibleDetail(footprint * scale.y)
                          * smoothstep(0.22f, 0.68f, blocks.w + 0.20f * worn.w);

        rockTone = rockAmount * (0.30f * (blocks.w - 0.5f) * blockWeight
                               + 0.24f * (worn.w - 0.5f) * wornWeight
                               + 0.32f * (flecks.w - 0.5f) * stoneWeight
                               + 0.12f * (lip - 0.5f) * ledgeWeight);
        rockSlope = rockAmount * (0.14f * blocks.xyz * blockWeight + 0.10f * wornSlope * wornWeight
                                + 0.20f * fleckSlope * stoneWeight
                                + 0.20f * lipDerivative * faultGradient * ledgeWeight);
    }

    // タイヤが砂を押し固めた場所では、砂紋の明暗と起伏をともに弱める。
    rippleAmount *= 1.0f - 0.85f * track;
    float tone = -0.19f * track + sandBedTone + GRAIN_CONTRAST * grain.w + 0.14f * driftValue
               + sand * 0.06f * stoneValue + 0.085f * rippleAmount * ripple
               + rockTone;
    colorScale = max(0.0f, 1.0f + DETAIL_AMOUNT * tone);

    float3 slope = float3(trackSlope.x, 0, trackSlope.y)
                 + sandBedSlope
                 + rippleGradient * (0.23f * RIPPLE_SPACING * rippleSlope * rippleAmount)
                 + rockSlope
                 + GRAIN_SLOPE * grain.xyz
                 + 0.08f * sand * stone.xyz * stoneWeight;

    // 合成した傾きのうち、地表に沿う成分だけを法線に反映する。
    float3 surfaceSlope = slope - normal * dot(slope, normal);
    normal = normalize(normal - DETAIL_AMOUNT * surfaceSlope);
}

// 中心とその両側の輝度差から、岩肌に使う局所的な明暗だけを取り出す。
float SideRockContrast(float2 uv, float2 dx, float2 dy)
{
    const float3 luma = float3(0.2126f, 0.7152f, 0.0722f);
    const float2 tap = float2(0.0042f, 0.0031f);
    float luminance = dot(g_Texture.SampleGrad(g_SamplerState, uv, dx, dy).rgb, luma);
    float3 left = g_Texture.SampleGrad(g_SamplerState, uv - tap, dx, dy).rgb;
    float3 right = g_Texture.SampleGrad(g_SamplerState, uv + tap, dx, dy).rgb;
    float localMean = dot(0.5f * (left + right), luma);
    float contrast = (luminance - localMean) / max(luminance + localMean, 0.001f);
    float2 edge = 0.5f - abs(frac(uv) - 0.5f);
    return clamp(contrast, -0.36f, 0.36f) * smoothstep(0.006f, 0.04f, min(edge.x, edge.y));
}

float4 TerrainAlbedo(float2 uv, float3 terrainNormal, float cliffWeight, float3 worldPos)
{
    float4 base = g_Texture.Sample(g_SamplerState, uv);
    float2 uvDx = ddx(uv), uvDy = ddy(uv);
    float smoothAmount = smoothstep(0.72f, 0.94f, terrainNormal.y) * SAND_BASE_SMOOTH * saturate(DETAIL_AMOUNT);
    if (smoothAmount > 0.0f)
    {

        // 平地では周囲4点の平均色を混ぜ、元画像の細かな色むらを抑える。
        uint width, height;
        g_Texture.GetDimensions(width, height);
        float2 radius = 6.0f / max(float2(width, height), float2(1, 1));
        float2 dx = float2(0.94f, 0.34f) * radius;
        float2 dy = float2(-0.34f, 0.94f) * radius;
        float3 local = 0.25f * (g_Texture.SampleGrad(g_SamplerState, uv - dx, uvDx, uvDy).rgb
                              + g_Texture.SampleGrad(g_SamplerState, uv + dx, uvDx, uvDy).rgb
                              + g_Texture.SampleGrad(g_SamplerState, uv - dy, uvDx, uvDy).rgb
                              + g_Texture.SampleGrad(g_SamplerState, uv + dy, uvDx, uvDy).rgb);
        base.rgb = lerp(base.rgb, local, smoothAmount);
    }

    // 高さを含む2方向から同じ縮尺で投影し、斜面の向きに応じて混ぜる。
    float3 sidePos = worldPos / (ROCK_ATLAS_SPAN * max(DETAIL_SCALE, 0.001f));
    float3 sideDx = ddx(sidePos), sideDy = ddy(sidePos);
    if (cliffWeight > 0.0f)
    {
        float2 weights = terrainNormal.xz * terrainNormal.xz;
        weights *= weights;
        float weightX = weights.x / max(weights.x + weights.y, 0.00001f);
        float contrastX = SideRockContrast(sidePos.zy + float2(0.34f, 0.48f), sideDx.zy, sideDy.zy);
        float contrastZ = SideRockContrast(sidePos.xy + float2(0.62f, 0.41f), sideDx.xy, sideDy.xy);
        float contrast = lerp(contrastZ, contrastX, weightX);
        uint atlasWidth, atlasHeight, levels;
        g_Texture.GetDimensions(0u, atlasWidth, atlasHeight, levels);

        // 遠景用の縮小画像がない場合は、投影面が細かくなるほど明暗差を弱める。
        if (levels == 1u)
        {
            float2 dims = float2(atlasWidth, atlasHeight);
            float footprintX = max(length(sideDx.zy * dims), length(sideDy.zy * dims));
            float footprintZ = max(length(sideDx.xy * dims), length(sideDy.xy * dims));
            contrast = lerp(contrastZ * (1.0f - smoothstep(1.0f, 4.0f, footprintZ)),
                            contrastX * (1.0f - smoothstep(1.0f, 4.0f, footprintX)), weightX);
        }

        float3 rockTint = g_Texture.SampleLevel(g_SamplerState, CLIFF_TINT_UV, 5.0f).rgb;
        rockTint *= 1.0f + 1.35f * contrast;
        base.rgb = lerp(base.rgb, rockTint, cliffWeight);
    }
    return base;
}

// 岩肌の拡散光を少し回り込ませ、遠景で平滑化された法線が作る長い陰影を和らげる。
float RockDiffuse(float nDotL, float cliffWeight)
{
    float wrap = 0.38f * cliffWeight;
    return saturate((nDotL + wrap) / (1.0f + wrap));
}

// 上層の薄い砂煙と、地表を速く流れる細い筋を重ねる。風下へ進むにつれて筋の形も変化させる。
float WindDustDensity(float2 low, float2 high, float footprint, float time)
{
    float2 travel = float2(DUST_SPEED * time, 0.0f);
    float gust = CloudNoise((high - travel * 0.60f) / float2(32.0f, DUST_GUST_WIDTH) + float2(13, 37));
    float swirl = CloudNoise((low - travel * 0.90f) / float2(9.0f, 4.0f) + float2(41, 19));
    float bend = (swirl - 0.5f) * VisibleDetail(footprint / 4.0f);

    float2 cloudUV = (high - travel * 0.75f) / float2(16.0f, 5.5f) + float2(0.32f, 0.85f) * bend;
    float2 streakUV = (low - travel * 1.15f) / float2(6.0f, DUST_STREAK_WIDTH) + float2(0.48f, 1.70f) * bend;
    float cloud = CloudNoise(cloudUV + float2(5, 23));
    float streak = CloudNoise(streakUV + float2(29, 7));

    // 遠くでは細い筋から順に弱め、大きな砂煙だけを薄く残す。
    cloud = lerp(0.5f, cloud, VisibleDetail(footprint / 5.5f));
    float veil = smoothstep(0.42f, 0.82f, 0.60f * gust + 0.40f * cloud);
    float strands = smoothstep(0.43f, 0.77f, streak + 0.25f * bend) * VisibleDetail(footprint / DUST_STREAK_WIDTH);

    // 砂煙が薄い場所でも、風下へ流れる筋の濃淡を残す。
    return 0.44f * veil + 0.56f * strands * lerp(0.65f, 1.0f, veil);
}

// 視線上の高さが異なる2点で砂埃を調べ、地表の砂紋との間に視差を付ける。
float3 ApplyWindDust(float3 color, float3 worldPos, float3 terrainNormal, float visibility, float3 toSun)
{
    float3 toEye = cameraPosition - worldPos;
    float cameraDistance = length(toEye);
    float footprint = max(length(ddx(worldPos)), length(ddy(worldPos)));

    // 車の足元と岩壁を避け、地表を浅い角度で見るほど砂埃が重なって見えるようにする。
    float sand = smoothstep(0.74f, 0.94f, terrainNormal.y);
    float grazing = 1.0f - smoothstep(0.18f, 0.60f, abs(toEye.y) / max(cameraDistance, 0.001f));
    float2 windPos = WindCoordinates(worldPos);
    float weight = DUST_STRENGTH * sand * grazing * smoothstep(8.0f, 22.0f, cameraDistance);
    weight *= VisibleDetail(footprint / DUST_GUST_WIDTH);
    weight *= DustWindStrength(windPos.x, 0.0f);

    float3 result = color;
    [branch]
    if (directionalLight.enable && weight > 0.0f)
    {
        // 地平線付近で視線と地表が平行になっても、参照位置が遠くへ飛ばないようにする。
        float2 shift = WindCoordinates(toEye);
        shift *= rsqrt(toEye.y * toEye.y + 0.0064f * dot(shift, shift) + 1.0f);
        float2 low = windPos + 0.20f * shift;
        float2 high = windPos + 0.85f * shift;

        // タイヤ跡の時刻は4096秒で2048秒に戻る。直前だけ次の時刻の模様へ滑らかに移す。
        float time = trackTiming.x;
        float density = WindDustDensity(low, high, footprint, time);
        [branch]
        if (time > 4080.0f)
        {
            float next = WindDustDensity(low, high, footprint, time - 2048.0f);
            density = lerp(density, next, smoothstep(4080.0f, 4096.0f, time));
        }

        // 雲や車体の影を通る砂埃は、砂色と逆光の両方を弱める。
        float3 dust = DUST_COLOR * lerp(0.68f, 1.0f, visibility);
        float opacity = density * weight;
        float3 direction = -toEye / max(cameraDistance, 0.001f);
        float3 backlight = DustBacklight(direction, toSun);
        result = lerp(color, dust, opacity);
        result = ApplyDustBacklight(result, backlight, opacity * visibility);
    }
    return result;
}

float4 main(in PS_IN input) : SV_Target
{

    // 地形の元の法線は岩色の合成に使い、細部の傾きを加えた法線は照明に使う。
    float3 terrainNormal = normalize(input.nrm.xyz);
    float3 N = terrainNormal;
    float detailColorScale;
    float cliffWeight;
    ApplyDesertDetail(input.worldPos.xyz, N, detailColorScale, cliffWeight);

    float4 textureColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
    if (material.textureEnable)
    {
        textureColor = TerrainAlbedo(input.tex, terrainNormal, cliffWeight, input.worldPos.xyz);
    }

    float4 baseColor = textureColor * input.col;
    baseColor.rgb *= detailColorScale;

    float3 ambient = float3(0, 0, 0);
    float3 diffuse = float3(0, 0, 0);
    float3 toSun = SunDirection();
    float visibility = 0.0f;

    if (directionalLight.enable)
    {
        // 環境光がない材質でも、日差しの一部を空や砂地からの間接光に回す。
        float3 sunlight = directionalLight.diffuse.rgb * material.diffuse.rgb;
        float fill = 0.10f * HEMISPHERE_STRENGTH;
        float skyWeight = saturate(N.y * 0.5f + 0.5f);
        ambient = directionalLight.ambient.rgb * material.ambient.rgb;
        ambient = max(ambient, sunlight * fill) * HemisphereTint(skyWeight);

        // 雲と車体の影は直射光だけに掛け、岩陰にも空と砂地の色を残す。
        float diffuseFactor = RockDiffuse(dot(N, toSun), cliffWeight);
        visibility = CloudVisibility(input.worldPos.xyz, toSun) * ProxyVisibility(input.worldPos.xyz);
        float directLight = diffuseFactor * visibility;
        float3 tint = DaylightTint(directLight);
        ambient *= tint;
        diffuse = sunlight * ((1.0f - fill) * directLight) * tint;
    }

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

            float denom = pointLights[i].attenuation.x
                        + pointLights[i].attenuation.y * d
                        + pointLights[i].attenuation.z * (d * d);
            float att = 1.0f / max(denom, 0.0001f);

            float diffFactor_pt = saturate(dot(N, L_pt));
            float3 diffColor_pt = diffFactor_pt * pointLights[i].diffuse.rgb * material.diffuse.rgb;

            diffuse_point += diffColor_pt * att;
        }
    }

    float3 totalDiffuse = diffuse + diffuse_point;

    float4 finalColor;
    finalColor.rgb = (ambient + totalDiffuse) * baseColor.rgb + material.emission.rgb;
    finalColor.a = baseColor.a * material.diffuse.a;

    // 砂埃にも地形と同じ距離フォグを掛け、遠景の霞になじませる。
    finalColor.rgb = ApplyWindDust(finalColor.rgb, input.worldPos.xyz, terrainNormal, visibility, toSun);
    finalColor.rgb = ApplyDistanceFog(finalColor.rgb, cameraPosition, input.worldPos.xyz, toSun);

    // カメラと地形の間に漂う砂埃だけを、遠景の霞より手前に重ねる。
    float3 viewRay = input.worldPos.xyz - cameraPosition;
    float sceneDistance = length(viewRay);
    finalColor.rgb = ApplyAirDust(finalColor.rgb, viewRay / max(sceneDistance, 0.001f), sceneDistance, toSun);

    return finalColor;
}