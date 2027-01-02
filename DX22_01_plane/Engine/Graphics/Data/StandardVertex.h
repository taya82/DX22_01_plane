#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// 標準の頂点データを表す構造体
        /// </summary>
        struct StandardVertex
        {
            Common::Math::Vector3 position;
            Common::Math::Vector3 normal;
            Common::Math::Color color;
            Common::Math::Vector2 uv;
        };
    }  // namespace Data
}  // namespace Graphics