#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// デフォルトの頂点データを表す構造体
        /// </summary>
        struct DefaultVertex
        {
            Common::Math::Vector3 position;
            Common::Math::Color color;
        };
    }  // namespace Data
}  // namespace Graphics