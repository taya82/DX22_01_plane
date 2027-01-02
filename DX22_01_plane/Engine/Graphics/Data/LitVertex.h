#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// ライト付きの頂点データを表す構造体
        /// </summary>
        struct LitVertex
        {
            Common::Math::Vector3 position;
            Common::Math::Vector3 normal;
            Common::Math::Color color;
        };
    }  // namespace Data
}  // namespace Graphics