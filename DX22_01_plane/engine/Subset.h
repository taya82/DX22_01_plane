#pragma once

#include <string>

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// サブセット構造体
        /// </summary>
        struct Subset
        {
            std::string meshName;
            std::string materialName;        // マテリアル名
            unsigned int indexNum      = 0;  // インデックス数
            unsigned int vertexNum     = 0;  // 頂点数
            unsigned int indexBase     = 0;  // インデックスの開始位置
            unsigned int vertexBase    = 0;  // 頂点の開始位置
            unsigned int materialIndex = 0;  // マテリアル配列のインデックス
        };
    }  // namespace Data
}  // namespace Graphics