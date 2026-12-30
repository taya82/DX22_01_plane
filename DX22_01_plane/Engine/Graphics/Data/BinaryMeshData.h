#pragma once

#include <optional>
#include <string>
#include <vector>

#include "MeshFormat.h"
#include "StandardVertex.h"

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// 描画と衝突判定で共通して使用するバイナリメッシュデータ
        /// </summary>
        struct BinaryMeshData
        {
            MeshFormat::Header header {};  // ファイルヘッダー

            std::vector<StandardVertex> vertices;     // メッシュローカル空間の頂点
            std::vector<MeshFormat::Index> indices;   // メッシュごとの頂点インデックス
            std::vector<MeshFormat::Mesh> meshes;     // メッシュごとのデータ範囲と境界
            std::vector<MeshFormat::Node> nodes;      // ノード階層と初期ローカル行列
            std::vector<MeshFormat::Subset> subsets;  // 描画順に並べたメッシュとノードの組
            std::vector<MeshFormat::Range> ranges;    // 地形の描画区画

            std::vector<MeshFormat::Material> materials;  // マテリアル情報
            std::vector<MeshFormat::Texture> textures;    // テクスチャの参照情報
            std::vector<MeshFormat::Image> images;        // 内蔵画像の格納位置とサイズ

            std::vector<MeshFormat::Bone> bones;      // ボーン情報
            std::vector<MeshFormat::Weight> weights;  // 頂点ごとのボーンウェイト

            std::vector<char> strings;             // 文字列テーブル
            std::vector<unsigned char> imageData;  // 内蔵画像のデータ

            /// <summary>
            /// 検証済みのオフセットから文字列を取得する
            /// </summary>
            /// <param name="offset">文字列テーブルの先頭からのバイト数</param>
            /// <returns>指定した文字列の先頭ポインタ</returns>
            [[nodiscard]] auto GetString(MeshFormat::Index offset) const -> const char*
            {
                return strings.data() + offset;
            }
        };

        // バイナリメッシュを読み込み、データの整合性を検証する
        [[nodiscard]] std::optional<BinaryMeshData> LoadBinaryMesh(const std::string& filename);
    }  // namespace Data
}  // namespace Graphics
