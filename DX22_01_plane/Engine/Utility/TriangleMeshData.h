#pragma once

#include <SimpleMath.h>
#include <cstdint>
#include <string>
#include <vector>

namespace Utility
{
    /// <summary>
    /// 初期ノード変換を適用済みの三角形データ。描画リソースやPhysXに依存しない。
    /// 手続き生成する場合も、3個のインデックスを1組として三角形を格納する。
    /// </summary>
    struct TriangleMeshData
    {
        std::vector<DirectX::SimpleMath::Vector3> positions;
        std::vector<uint32_t> indices;
    };

    // 指定されたファイルから三角形メッシュデータを読み込む。
    [[nodiscard]] bool LoadTriangleMeshData(const std::string& filename, bool flip, float unitScale, TriangleMeshData& output);
}  // namespace Utility
