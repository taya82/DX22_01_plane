#pragma once

#include <SimpleMath.h>

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// ライトなしのテクスチャ付き頂点データを表す構造体
        /// </summary>
        struct UnlitTextureVertex
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Color color;
            DirectX::SimpleMath::Vector2 uv;
        };
    }  // namespace Data
}  // namespace Graphics