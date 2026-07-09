#pragma once

#include <SimpleMath.h>

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// ライト付きの頂点データを表す構造体
        /// </summary>
        struct LitVertex
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Vector3 normal;
            DirectX::SimpleMath::Color color;
        };
    }  // namespace Data
}  // namespace Graphics