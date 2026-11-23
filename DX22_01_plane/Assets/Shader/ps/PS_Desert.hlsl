#include "../Common.hlsl"
#include "../ShadowCommon.hlsl"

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

// World-space sizes assume Y up and approximately one world unit per metre.
// DETAIL_AMOUNT = 0 gives the original Standard lighting and terrain color.
static const float DETAIL_AMOUNT = 1.0f;
static const float DETAIL_SCALE = 1.0f;       // Larger values enlarge all features.
static const float GRAIN_SIZE = 0.075f;       // Fixed grain cell, in world units at DETAIL_SCALE = 1.
static const float GRAIN_CONTRAST = 0.08f;    // Shared grain brightness contrast over the whole terrain.
static const float GRAIN_SLOPE = 0.07f;       // Shared dry surface relief.
static const float RIPPLE_SPACING = 0.65f;    // Average distance between sand crests.
static const float RIPPLE_STRENGTH = 0.32f;
static const float ROCK_STRENGTH = 0.85f;
static const float CLIFF_WEATHERING_SIZE = 4.6f;
static const float OUTCROP_SIZE = 9.0f;      // Metre-scale fractures visible from the road.
static const float ROCK_ATLAS_SPAN = 1450.0f; // World units across the full source image.
// A representative sandstone colour from L1 Color 4K, sampled at a fixed UV.
static const float2 CLIFF_TINT_UV = float2(0.64f, 0.56f);

// World-space distances at DETAIL_SCALE = 1; one unit is about one metre.
static const float DEPOSIT_SIZE = 3.2f;      // Approximate crosswind scale in world units.
static const float DEPOSIT_STRENGTH = 0.75f; // Scales the tone and relief of the sand bed.
static const float SAND_BASE_SMOOTH = 0.72f;

float LatticeValue(uint key)
{
    key ^= key >> 16;
    key *= 0x7feb352du;
    key ^= key >> 15;
    key *= 0x846ca68bu;
    key ^= key >> 16;
    return float(key >> 8) * (1.0f / 16777216.0f);
}

// xyz is the analytic gradient with respect to p; w is the scalar noise.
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

// A feature disappears gradually as its spacing approaches two pixels.
float VisibleDetail(float cellsPerPixel)
{
    return 1.0f - smoothstep(0.16f, 0.50f, cellsPerPixel);
}

// A scalar phase in cycles lets us filter a ridge along its actual orientation.
float BandVisibility(float3 phaseGradient, float3 pixelX, float3 pixelY)
{
    return VisibleDetail(abs(dot(phaseGradient, pixelX)) + abs(dot(phaseGradient, pixelY)));
}

// xyz = shading slope, w = signed brightness variation. The sample position is measured in grain cells.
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

// Orient the rock field obliquely and return its gradient in the original coordinate frame.
float4 SampleRockField(float3 p)
{
    const float3 axisU = float3(-2,  2,  1) / 3.0f;
    const float3 axisV = float3( 1,  2, -2) / 3.0f;
    const float3 axisW = float3(-2, -1, -2) / 3.0f;
    float3 q = float3(dot(p, axisU), dot(p, axisV), dot(p, axisW));
    float4 n = TerrainNoise(q + float3(23, 47, 71));
    return float4(n.x * axisU + n.y * axisV + n.z * axisW, n.w);
}

// Sample a horizontal wind-aligned field and transform its gradient back to world space.
float4 SampleSandBed(float2 uv, float3 alongGradient, float3 acrossGradient)
{
    float4 bed = TerrainNoise(float3(uv, 17.36f));
    return float4(bed.x * alongGradient + bed.y * acrossGradient, bed.w);
}

void ApplyDesertDetail(float3 worldPos, inout float3 normal, out float colorScale, out float cliffWeight)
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

    // Smooth transition from deposited sand on level ground to exposed rock.
    float rock = 1.0f - smoothstep(0.57f, 0.88f, normal.y + 0.10f * driftValue);
    float sand = 1.0f - rock;

    // The same metre-scale variation breaks wind crests and weathers exposed stone.
    float4 stone = TerrainNoise(p / 0.70f + float3(3, 41, 19));
    float stoneWeight = VisibleDetail(footprint / 0.70f);
    float stoneValue = (2.0f * stone.w - 1.0f) * stoneWeight;
    float3 stoneGradient = stone.xyz * (2.0f * stoneWeight / 0.70f);

    // Wind bends the crests in patches. A second harmonic sharpens the windward face.
    const float3 wind = float3(0.80f, 0.0f, 0.60f);
    float rippleFrequency = rcp(max(RIPPLE_SPACING, 0.001f));
    float ripplePhase = dot(p, wind) * rippleFrequency + 1.75f * driftValue + 0.10f * stoneValue;
    float3 rippleGradient = wind * rippleFrequency + 1.75f * driftGradient + 0.10f * stoneGradient;
    float rippleAngle = tau * frac(ripplePhase);
    float fundamental = BandVisibility(rippleGradient, pixelX, pixelY);
    float harmonic = BandVisibility(2.0f * rippleGradient, pixelX, pixelY);
    float ripple = sin(rippleAngle) * fundamental + 0.18f * sin(2.0f * rippleAngle) * harmonic;
    float rippleSlope = cos(rippleAngle) * fundamental + 0.36f * cos(2.0f * rippleAngle) * harmonic;
    float rippleAmount = sand * RIPPLE_STRENGTH * lerp(0.18f, 1.0f, smoothstep(-0.35f, 0.28f, driftValue));

    // Use the same world-space grain field from the tires to the horizon.
    float4 grain = SampleGrain(p / GRAIN_SIZE);

    // Use the unperturbed terrain normal: full cover up to 20 degrees, none from 35 degrees.
    float depositCover = sand * smoothstep(0.819152f, 0.939693f, normal.y);
    float sandBedTone = 0.0f;
    float3 sandBedSlope = float3(0, 0, 0);
    if (depositCover > 0.0f)
    {
        const float3 crosswind = float3(-wind.z, 0.0f, wind.x);
        float2 windPos = float2(dot(p, wind), dot(p, crosswind));
        float2 bedFrequency = float2(0.48f, 1.0f) / DEPOSIT_SIZE;
        float2 bedUV = windPos * bedFrequency + float2(23, 7) + float2(0.24f, 0.85f) * driftValue;
        float4 bed = SampleSandBed(bedUV, wind * bedFrequency.x + 0.24f * driftGradient,
                                   crosswind * bedFrequency.y + 0.85f * driftGradient);

        // Sand collects in low, elongated banks, with slightly more cover on lee slopes.
        float lee = dot(normal, wind);
        float coverT = saturate((bed.w + 0.16f * lee - 0.28f) / 0.48f);
        float cover = coverT * coverT * (3.0f - 2.0f * coverT);
        float coverDerivative = (6.0f / 0.48f) * coverT * (1.0f - coverT);
        float3 coverGradient = coverDerivative * bed.xyz;
        float bedVisibility = VisibleDetail(footprint * bedFrequency.y);

        // Separate shallow scours taper out where the surrounding sand thickens.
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

        // Finer ripples favour sand banks. Harder ground shows a few small pebbles.
        rippleAmount *= lerp(1.0f, 0.12f + 0.70f * cover, saturate(bedWeight) * bedVisibility);
        float4 chips = TerrainNoise(p / 0.24f + float3(57, 31, 9));
        float hardpan = bedWeight * smoothstep(0.18f, 0.88f, exposed);
        float chipWeight = hardpan * VisibleDetail(footprint / 0.24f);
        float pebbleT = saturate((chips.w - 0.50f) / 0.34f);
        float pebbles = pebbleT * pebbleT * (3.0f - 2.0f * pebbleT);
        sandBedTone += 0.14f * hardpan * stoneValue + 0.20f * chipWeight * (pebbles - 0.18f);
        sandBedSlope += 0.18f * hardpan * stoneWeight * stone.xyz
                      + 0.12f * chipWeight * (6.0f / 0.34f) * pebbleT * (1.0f - pebbleT) * chips.xyz;
    }

    // Retire the overhead atlas on the lower slopes before its long texels dominate.
    float exposedRock = 1.0f - smoothstep(0.754710f, 0.939693f, normal.y); // 41 to 20 degrees.
    float rockCover = max(rock, exposedRock);
    cliffWeight = rockCover * saturate(DETAIL_AMOUNT);
    float rockAmount = rockCover * ROCK_STRENGTH;

    // Break up the rock at several scales, independently of the sand deposits.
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
        // Slightly flatter rock fragments intersect the wall in short, broken ledges.
        // All axes use world units. The field has no periodic height bands or UV seams.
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

    float tone = sandBedTone + GRAIN_CONTRAST * grain.w + 0.14f * driftValue
               + sand * 0.06f * stoneValue + 0.085f * rippleAmount * ripple
               + rockTone;
    colorScale = max(0.0f, 1.0f + DETAIL_AMOUNT * tone);

    float3 slope = sandBedSlope + rippleGradient * (0.23f * RIPPLE_SPACING * rippleSlope * rippleAmount)
                 + rockSlope
                 + GRAIN_SLOPE * grain.xyz
                 + 0.08f * sand * stone.xyz * stoneWeight;
    float3 surfaceSlope = slope - normal * dot(slope, normal);
    normal = normalize(normal - DETAIL_AMOUNT * surfaceSlope);
}

// Extract local contrast. Broad colours printed in the terrain atlas would read as a second landscape.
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

    // Side projections include height. Use the whole atlas at a fixed scale with no mirrored tiles.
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

// A little diffuse wrap softens the long streaks from the smoothed LOD normals.
float RockDiffuse(float nDotL, float cliffWeight)
{
    float wrap = 0.38f * cliffWeight;
    return saturate((nDotL + wrap) / (1.0f + wrap));
}

float4 main(in PS_IN input) : SV_Target
{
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

    if (directionalLight.enable)
    {
        float3 L = normalize(-directionalLight.direction.xyz);

        ambient = directionalLight.ambient.rgb * material.ambient.rgb;

        float diffuseFactor = RockDiffuse(dot(N, L), cliffWeight);
        diffuse = diffuseFactor * directionalLight.diffuse.rgb * material.diffuse.rgb;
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
    finalColor.rgb = (finalColor.rgb - material.emission.rgb) * ProxyVisibility(input.worldPos.xyz) + material.emission.rgb;

    return finalColor;
}
