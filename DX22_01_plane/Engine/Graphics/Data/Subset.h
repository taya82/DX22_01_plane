#pragma once

#include <cstddef>
#include <string>

#include "ModelNode.h"

namespace Graphics
{
    namespace Data
    {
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
        };
    }  // namespace Data
}  // namespace Graphics
