#pragma once

#include <assimp/Importer.hpp>
#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cstddef>
#include <limits>
#include <memory>
#include <my/observer_ptr.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/common/NonCopyable.h"

namespace Graphics
{
    namespace Assets
    {
        class TextureAsset;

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

            // モデル内のノード階層情報
            struct ModelNode
            {
                std::string name;                       // ノード名
                aiMatrix4x4 initialLocalTransform;      // 親ノードから見た初期ローカル行列
                std::size_t parentIndex;                // 親ノードのインデックス
                std::vector<std::size_t> childIndices;  // 子ノードのインデックス一覧
            };

            struct Subset
            {
                std::string meshName;      // メッシュ名
                std::string materialName;  // マテリアル名
                std::size_t nodeIndex;     // このサブセットを所有するノードのインデックス
                bool useNodeTransform;     // 描画時に所属ノードの変換を適用するかどうか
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

            static constexpr std::size_t INVALID_NODE_INDEX = (std::numeric_limits<std::size_t>::max)();

        public:
            // モデル読み込み
            [[nodiscard]] bool LoadModel(const std::string& filename, const std::string& texturedirectory, bool flip = false);

            // ボーン情報があるかどうか
            [[nodiscard]] bool HasBones() const
            {
                return !m_bones.empty();
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetVertices() const -> const std::vector<std::vector<Vertex>>&
            {
                return m_vertices;
            }

            [[nodiscard]] auto GetIndices() const -> const std::vector<std::vector<unsigned int>>&
            {
                return m_indices;
            }

            [[nodiscard]] auto GetNodes() const -> const std::vector<ModelNode>&
            {
                return m_nodes;
            }

            [[nodiscard]] std::size_t GetRootNodeIndex() const
            {
                return m_rootNodeIndex;
            }

            [[nodiscard]] auto GetSubsets() const -> const std::vector<Subset>&
            {
                return m_subsets;
            }

            [[nodiscard]] auto GetMaterials() const -> const std::vector<Material>&
            {
                return m_materials;
            }

            [[nodiscard]] auto GetTextures() const -> const std::vector<std::shared_ptr<const TextureAsset>>&
            {
                return m_textures;
            }

            [[nodiscard]] auto GetBones() const -> const std::unordered_map<std::string, BoneData>&
            {
                return m_bones;
            }

            [[nodiscard]] auto GetBoneIndexMap() const -> const std::unordered_map<std::string, int>&
            {
                return m_boneIndexMap;
            }

        private:
            std::vector<std::vector<Vertex>> m_vertices;
            std::vector<std::vector<unsigned int>> m_indices;
            std::vector<ModelNode> m_nodes;
            std::vector<Subset> m_subsets;
            std::vector<Material> m_materials;
            std::vector<std::shared_ptr<const TextureAsset>> m_textures;

            std::unordered_map<std::string, BoneData> m_bones;
            std::unordered_map<std::string, int> m_boneIndexMap;

            std::size_t m_rootNodeIndex = INVALID_NODE_INDEX;

        private:
            // マテリアル情報の取得
            void ParseMaterialData(const aiScene* pScene, const std::string& texturedirectory, const std::string& filename);

            // 指定メッシュのボーン情報の取得
            void ParseBoneData(const aiMesh* mesh);

            // ノード階層を走査し、ノード情報とノードが参照するサブセット情報を生成
            [[nodiscard]] std::size_t CollectNodeHierarchy(const aiScene* pScene,
                                                           const aiNode* node,
                                                           std::size_t parentIndex,
                                                           const std::vector<unsigned int>& vertexBases,
                                                           const std::vector<unsigned int>& indexBases,
                                                           std::vector<bool>& outReferencedMeshes);
        };
    }  // namespace Assets
}  // namespace Graphics
