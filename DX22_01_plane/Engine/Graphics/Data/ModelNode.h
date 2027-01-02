#pragma once

#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"

namespace Graphics
{
    namespace Data
    {
        // 有効なノードを参照していないことを表すインデックス
        inline constexpr std::size_t INVALID_NODE_INDEX = (std::numeric_limits<std::size_t>::max)();

        /// <summary>
        /// モデル内のノード階層情報
        /// </summary>
        struct ModelNode
        {
            std::string name;  // ノード名

            // 親ノードから見た、モデルファイル内の初期ローカル変換
            Common::Math::Matrix initialLocalTransform = Common::Math::Matrix::Identity;

            // このノードに属する静的メッシュの境界箱（ノードのローカル座標）
            std::optional<Common::Math::Bounds> localBounds;

            std::size_t parentIndex = INVALID_NODE_INDEX;  // 親ノードのインデックス
            std::vector<std::size_t> childIndices;         // 子ノードのインデックス一覧
        };
    }  // namespace Data
}  // namespace Graphics
