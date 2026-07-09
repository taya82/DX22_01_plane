#pragma once

#include <DirectXCollision.h>
#include <SimpleMath.h>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <memory>
#include <my/observer_ptr.h>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Bounds.h"
#include "Material.h"
#include "MeshBuffer.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderAsset;
        class TextureAsset;

        /// <summary>
        /// サブセット構造体
        /// </summary>
        struct Subset
        {
            std::string materialName;        // マテリアル名
            unsigned int indexNum      = 0;  // インデックス数
            unsigned int vertexNum     = 0;  // 頂点数
            unsigned int indexBase     = 0;  // インデックスの開始位置
            unsigned int vertexBase    = 0;  // 頂点の開始位置
            unsigned int materialIndex = 0;  // マテリアル配列のインデックス
        };

        /// <summary>
        /// メッシュを表す構造体
        /// </summary>
        struct Mesh
        {
            std::unique_ptr<Resources::MeshBuffer> pMeshBuffer;  // GPUバッファ
            std::vector<Subset> subsets;                         // サブセット情報
            Game::Math::Bounds bounds;                           // バウンディングボックス
        };

        /// <summary>
        /// 3Dモデルを表現するクラス
        /// </summary>
        class Model
        {
        public:
            /// <summary>
            /// 1ボーンの静的データ
            /// </summary>
            struct Bone
            {
                std::string name;
                DirectX::SimpleMath::Matrix offsetMatrix;  // バインドポーズ逆行列（静的・ロード時に確定）
                int index = -1;                            // 定数バッファ内の配列番号
            };

        private:
            Mesh m_mesh;                                         // メッシュデータ
            std::vector<std::unique_ptr<Material>> m_materials;  // マテリアルデータ
            std::unordered_map<std::string, Bone> m_bones;       // ボーン

        private:
            // ビルダークラスだけがこのコンストラクタを呼び出せる
            Model(Mesh&& mesh,
                  std::vector<std::unique_ptr<Material>>&& materials,
                  std::unordered_map<std::string, Bone>&& bones);

        public:
            // --- ゲッター ---

            [[nodiscard]] my::observer_ptr<const Mesh> mesh() const
            {
                return my::observer_ptr<const Mesh>(&m_mesh);
            }

            [[nodiscard]] std::vector<my::observer_ptr<const Material>> materials() const;

            [[nodiscard]] const std::unordered_map<std::string, Bone>& bones() const
            {
                return m_bones;
            }

            [[nodiscard]] bool hasBones() const
            {
                return !m_bones.empty();
            }

        public:
            /// <summary>
            /// <para>Modelを構築するためのビルダークラス</para>
            /// <para>ビルダーしかModelを生成できない</para>
            /// </summary>
            class Builder
            {
            private:
                /// <summary>
                /// 組み立てに必要な情報をまとめた構造体
                /// </summary>
                struct Description
                {
                    std::unique_ptr<Resources::MeshBuffer> pMeshBuffer;
                    std::vector<Subset> subsets;
                    std::vector<Material::Data> loadedMaterials;
                    std::vector<std::unique_ptr<Material>> materials;
                    std::vector<std::shared_ptr<const TextureAsset>> loadedTextures;
                    std::unordered_map<std::string, Bone> bones;
                    std::vector<DirectX::SimpleMath::Vector3> positions;  // バウンディングボックス計算用
                };

            private:
                Description m_desc;

            private:
                // 内部構築用ヘルパー
                static DirectX::SimpleMath::Matrix ToMatrix(const aiMatrix4x4& m);

            public:
                Builder& Load(const std::string& filename, const std::string& textureDirectory = "", bool flip = false);

                // モデルの構築
                [[nodiscard]] std::unique_ptr<Model> Build();
            };
        };
    }  // namespace Assets
}  // namespace Graphics