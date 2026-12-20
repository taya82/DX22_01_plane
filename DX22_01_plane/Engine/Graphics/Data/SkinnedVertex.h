#pragma once

#include <SimpleMath.h>

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// スキニング用の頂点の構造体
        /// </summary>
        struct SkinnedVertex
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Vector3 normal;
            DirectX::SimpleMath::Color color;
            DirectX::SimpleMath::Vector2 uv;

            // ボーンスキニング用
            int boneIndex[4]    = {-1, -1, -1, -1};
            float boneWeight[4] = {0.f, 0.f, 0.f, 0.f};
            int boneCount       = 0;
        };
    }  // namespace Data
}  // namespace Graphics