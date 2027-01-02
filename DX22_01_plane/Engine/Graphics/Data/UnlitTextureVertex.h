#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// ライトなしのテクスチャ付き頂点データを表す構造体
        /// </summary>
        struct UnlitTextureVertex
        {
            Common::Math::Vector3 position;
            Common::Math::Color color;
            Common::Math::Vector2 uv;
        };
    }  // namespace Data
}  // namespace Graphics