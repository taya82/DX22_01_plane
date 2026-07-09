#define MAX_POINT_LIGHTS 10

struct DirectionalLight
{
    bool enable; // 使用するか否か
    bool3 dummy; // PADDING
    float4 direction; // 方向
    float4 diffuse; // 拡散反射用の光
    float4 ambient; // 環境光用の強さ
};

struct PointLight
{
    bool enable; // 使用フラグ (4 bytes)
    float range; // 届く範囲 (4 bytes)
    bool2 dummy; // アライメント調整 (8 bytes) -> 合計16bytes
    float4 position; // 位置
    float4 diffuse; // 色・強さ
    float4 attenuation; // 減衰係数 (x:定数, y:一次, z:二次)
};

struct Material
{
    float4 ambient;
    float4 diffuse;
    float4 specular;
    float4 emission;
    float shininess;
    bool textureEnable;
    bool2 dummy;
};