#include "../Common/Common.hlsl"
#include "../Common/DaylightCommon.hlsl"
#include "../Common/DustCommon.hlsl"
#include "../Common/ParticleCommon.hlsl"

VS_OUT main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    ParticleInstance particle = particles[instanceId];
    VS_OUT output = CreateParticleVertex(vertexId, particle);

    // 車輪が巻き上げる砂煙は重なりやすいので、粒子の中心で求めた逆光を弱く反映する。
    float3 direction = particle.centreRadius.xyz - cameraPosition;
    direction *= rsqrt(max(dot(direction, direction), 1.0e-8f));
    float3 toSun = SunDirection();
    float visibility = CloudVisibility(particle.centreRadius.xyz, toSun);
    float3 backlight = DustBacklight(direction, toSun) * (0.24f * visibility);
    output.col.rgb *= 1.0f + backlight;

    return output;
}
