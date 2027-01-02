#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Engine/Common/Math/MathTypes.h"

namespace Utility
{
    /// <summary>
    /// 初期ノード変換を適用済みの三角形データ。描画リソースやPhysXに依存しない。
    /// 手続き生成する場合も、3個のインデックスを1組として三角形を格納する。
    /// </summary>
    struct TriangleMeshData
    {
        std::vector<Common::Math::Vector3> positions;
        std::vector<uint32_t> indices;
    };

    // バイナリメッシュから衝突判定用の三角形データを読み込む。
    [[nodiscard]] bool LoadTriangleMeshData(const std::string& filename, float unitScale, TriangleMeshData& output);
}  // namespace Utility
