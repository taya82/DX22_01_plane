#pragma once

#include <assimp/Importer.hpp>
#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <my/observer_ptr.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/common/NonCopyable.h"

namespace Graphics
{
    namespace Assets
    {
        class TextureAsset;
    }
}  // namespace Graphics

namespace Utility
{
    /// <summary>
    /// Assimpを使ってモデルデータを読み込むクラス
    /// </summary>
    class AssimpParser : private Common::NonCopyable
    {
    public:
        // --- データ構造体 ---

        struct Vertex
        {
            std::string meshName;      // メッシュ名
            aiVector3D pos;            // 位置
            aiVector3D normal;         // 法線
            aiColor4D color;           // 頂点カラー
            aiVector3D texCoord;       // テクスチャ座標
            int materialIndex;         // マテリアルインデックス
            std::string materialName;  // マテリアル名

            // ボーンスキニング用
            int boneIndex[4]    = {-1, -1, -1, -1};
            float boneWeight[4] = {0.f, 0.f, 0.f, 0.f};
            int boneCount       = 0;
        };

        struct Subset
        {
            std::string meshName;      // メッシュ名
            std::string materialName;  // マテリアル名
            int materialIndex;         // マテリアルインデックス
            unsigned int vertexBase;   // 頂点バッファのベース
            unsigned int vertexNum;    // 頂点数
            unsigned int indexBase;    // インデックスバッファのベース
            unsigned int indexNum;     // インデックス数
        };

        struct Material
        {
            std::string materialName;  // マテリアル名
            aiColor4D ambient;         // アンビエント
            aiColor4D diffuse;         // ディフューズ
            aiColor4D specular;        // スペキュラ
            aiColor4D emission;        // エミッション
            float shininess;           // シャイネス
            std::string textureName;   // テクスチャ名
        };

        // 1頂点に対するボーンの影響情報
        struct BoneWeight
        {
            std::string boneName;  // ボーン名
            int vertexIndex;       // 影響を受ける頂点のインデックス
            float weight;          // 影響度（0〜1）
        };

        // 1ボーンのデータ
        struct BoneData
        {
            std::string boneName;             // ボーン名
            aiMatrix4x4 offsetMatrix;         // ボーンオフセット行列（バインドポーズの逆行列）
            std::vector<BoneWeight> weights;  // このボーンが影響する頂点リスト
        };

    private:
        std::vector<std::vector<Vertex>> m_vertices;
        std::vector<std::vector<unsigned int>> m_indices;
        std::vector<Subset> m_subsets;
        std::vector<Material> m_materials;
        std::vector<std::shared_ptr<const Graphics::Assets::TextureAsset>> m_textures;

        std::unordered_map<std::string, BoneData> m_bones;
        std::unordered_map<std::string, int> m_boneIndexMap;

    private:
        // マテリアル情報の取得
        void ParseMaterialData(const aiScene* pScene, const std::string& texturedirectory, const std::string& filename);

        // 指定メッシュのボーン情報の取得
        void ParseBoneData(const aiMesh* mesh);

        // ノード階層を走査し、各メッシュのモデル空間変換を取得
        void CollectMeshTransforms(const aiNode* node,
                                   const aiMatrix4x4& parentTransform,
                                   std::vector<aiMatrix4x4>& outTransforms,
                                   std::vector<std::string>& outNodeNames,
                                   std::vector<bool>& outAssigned) const;

    public:
        // モデル読み込み
        [[nodiscard]] bool LoadModel(const std::string& filename,
                                     const std::string& texturedirectory,
                                     bool flip = false);

        // ボーン情報があるかどうか
        [[nodiscard]] bool HasBones() const
        {
            return !m_bones.empty();
        }

    public:
        // --- ゲッター ---

        [[nodiscard]] auto vertices() const -> const std::vector<std::vector<Vertex>>&
        {
            return m_vertices;
        }

        [[nodiscard]] auto indices() const -> const std::vector<std::vector<unsigned int>>&
        {
            return m_indices;
        }

        [[nodiscard]] auto subsets() const -> const std::vector<Subset>&
        {
            return m_subsets;
        }

        [[nodiscard]] auto materials() const -> const std::vector<Material>&
        {
            return m_materials;
        }

        [[nodiscard]] auto textures() const -> const std::vector<std::shared_ptr<const Graphics::Assets::TextureAsset>>&
        {
            return m_textures;
        }

        [[nodiscard]] auto bones() const -> const std::unordered_map<std::string, BoneData>&
        {
            return m_bones;
        }

        [[nodiscard]] auto boneIndexMap() const -> const std::unordered_map<std::string, int>&
        {
            return m_boneIndexMap;
        }
    };
}  // namespace Utility
