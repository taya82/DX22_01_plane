#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// スキニング用の頂点の構造体
        /// </summary>
        struct SkinnedVertex
        {
            Common::Math::Vector3 position;
            Common::Math::Vector3 normal;
            Common::Math::Color color;
            Common::Math::Vector2 uv;

            // ボーンスキニング用
            int boneIndex[4]    = {-1, -1, -1, -1};
            float boneWeight[4] = {0.f, 0.f, 0.f, 0.f};
            int boneCount       = 0;
        };
    }  // namespace Data
}  // namespace Graphics