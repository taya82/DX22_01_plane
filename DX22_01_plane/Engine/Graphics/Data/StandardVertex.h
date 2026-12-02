#pragma once

#include <SimpleMath.h>

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// 標準の頂点データを表す構造体
        /// </summary>
        struct StandardVertex
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Vector3 normal;
            DirectX::SimpleMath::Color color;
            DirectX::SimpleMath::Vector2 uv;
        };
    }  // namespace Data
}  // namespace Graphics