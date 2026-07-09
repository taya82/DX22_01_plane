#pragma once

#include <SimpleMath.h>

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// デフォルトの頂点データを表す構造体
        /// </summary>
        struct DefaultVertex
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Color color;
        };
    }  // namespace Data
}  // namespace Graphics