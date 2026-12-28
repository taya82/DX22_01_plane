// 遠くの地形と地平線付近の空に共通で使う霞の色。
static const float3 FOG_COLOR = float3(0.66f, 0.70f, 0.76f);
static const float FOG_STRENGTH = 0.92f;
static const float FOG_START_DISTANCE = 120.0f; // 霞み始める距離（メートル）。
static const float FOG_HALF_DISTANCE = 850.0f;  // 基準の濃さで霞みが最大の半分に達するまでの距離（メートル）。

static const float HEIGHT_FOG_STRENGTH = 0.32f; // 低地で濃く、高地で薄くする割合。ゼロで距離だけを使う。
static const float HEIGHT_FOG_TOP = 450.0f;     // 霞が最も薄くなる標高（メートル）。
static const float SUN_SCATTER_STRENGTH = 0.65f;
static const float HORIZON_BLEND = 0.46f;  // 地平線で空に混ぜる霞の割合。
static const float HORIZON_HEIGHT = 0.16f; // 空の霞が消える視線の高さ（地平線から約9度）。
static const float3 HORIZON_TINT = float3(0.90f, 1.04f, 1.16f);
static const float HORIZON_LIGHT_STRENGTH = 0.31f; // 地平線付近の空と遠景の霞に広がる光の強さ。

// 太陽の方向に広がる暖かい光と、その周囲の狭い光を重ねる。明るい雲ほど色の変化を抑える。
float3 ApplySunScattering(float3 color, float3 direction, float3 toSun)
{
    float facing = saturate(dot(direction, toSun));
    float spread = facing * facing * (1.0f - smoothstep(0.0f, 0.85f, direction.y));
    float glow = pow(facing, 6.0f);
    float core = pow(facing, 96.0f);
    float amount = SUN_SCATTER_STRENGTH * (0.65f * spread + 0.40f * glow + 0.38f * core);

    // 太陽が画面の上にあるときも、その方角の地平線に暖かい光を残す。
    float sunSide = SunHeadingWeight(direction, toSun);
    float horizon = 1.0f - smoothstep(0.0f, 0.30f, abs(direction.y));
    float haze = HORIZON_LIGHT_STRENGTH * horizon * saturate(toSun.y * 4.0f);
    haze *= 0.30f + 0.70f * sunSide * sunSide;

    float3 light = float3(1.0f, 0.86f, 0.66f) * amount + float3(1.0f, 0.73f, 0.22f) * haze;
    return color + (1.0f - color) * saturate(light);
}

// 地平線に近い空だけに青みを残した薄い霞を掛け、遠くの地形の霞とは強さを分ける。
float3 ApplySkyAtmosphere(float3 color, float3 direction, float3 toSun)
{
    float horizon = 1.0f - smoothstep(0.0f, HORIZON_HEIGHT, abs(direction.y));
    color = lerp(color, FOG_COLOR * HORIZON_TINT, horizon * HORIZON_BLEND);
    return ApplySunScattering(color, direction, toSun);
}

// 視線の中点の標高で経路上の霞の濃さを近似する。手前の路面は標高に関係なく鮮明に保つ。
float3 ApplyDistanceFog(float3 color, float3 eyePosition, float3 worldPosition, float3 toSun)
{
    float3 offset = worldPosition - eyePosition;
    float cameraDistance = length(offset);
    float3 direction = offset / max(cameraDistance, 0.001f);
    float height = (eyePosition.y + worldPosition.y) * 0.5f;
    float altitude = smoothstep(0.0f, HEIGHT_FOG_TOP, height);
    float density = 1.0f + HEIGHT_FOG_STRENGTH * (1.0f - 2.0f * altitude);
    float fogDistance = max(cameraDistance - FOG_START_DISTANCE, 0.0f);
    float amount = 1.0f - exp2(-fogDistance * density / FOG_HALF_DISTANCE);
    float3 fogColor = ApplySunScattering(FOG_COLOR, direction, toSun);
    return lerp(color, fogColor, amount * FOG_STRENGTH);
}
