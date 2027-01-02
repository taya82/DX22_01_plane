#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Engine/Common/Math/Bounds.h"
#include "ModelNode.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// 単一の描画区画が参照する連続したインデックスとメッシュローカル空間での境界
        /// </summary>
        struct DrawRange
        {
            unsigned int indexBase;
            unsigned int indexNum;
            Common::Math::Bounds bounds;
        };

        /// <summary>
        /// サブセット構造体
        /// </summary>
        struct Subset
        {
            std::string meshName;      // メッシュ名
            std::string materialName;  // マテリアル名

            // このサブセットを所有するノードのインデックス
            std::size_t nodeIndex = INVALID_NODE_INDEX;

            // 描画時に所属ノードの変換を適用するかどうか
            bool useNodeTransform = false;

            unsigned int indexNum      = 0;  // インデックス数
            unsigned int vertexNum     = 0;  // 頂点数
            unsigned int indexBase     = 0;  // インデックスの開始位置
            unsigned int vertexBase    = 0;  // 頂点の開始位置
            unsigned int materialIndex = 0;  // マテリアル配列のインデックス
            std::vector<DrawRange> ranges;   // 空の場合はサブセット全体を一括で描画する
        };
    }  // namespace Data
}  // namespace Graphics
