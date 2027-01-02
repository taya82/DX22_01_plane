#include "../Common/ParticleCommon.hlsl"

VS_OUT main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    return CreateParticleVertex(vertexId, particles[instanceId]);
}
