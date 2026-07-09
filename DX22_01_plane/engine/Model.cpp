//インクルード=================================================
#include "Model.h"

#include "AssimpPerse.h"
#include "Material.h"
#include "Vertex3D.h"

//API
#include "DebugSystemAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Model::Model(Mesh&& mesh,
                     std::vector<std::unique_ptr<Material>>&& materials,
                     std::unordered_map<std::string, Bone>&& bones) :
            m_mesh(std::move(mesh)),
            m_materials(std::move(materials)),
            m_bones(std::move(bones))
        {}

        /// <summary>
        /// <para>マテリアルの配列を取得する関数</para>
        /// <para>内部で保持しているマテリアルはunique_ptrで所有しているため、外部にはobserver_ptrで渡す</para>
        /// </summary>
        /// <returns>マテリアルの配列</returns>
        std::vector<my::observer_ptr<const Material>> Model::materials() const
        {
            std::vector<my::observer_ptr<const Material>> result;

            for (const auto& mat : m_materials)
            {
                result.emplace_back(mat.get());
            }

            return result;
        }

        // =========================================================
        // Builder の実装
        // =========================================================

        ///　<summary>
        /// ファイルからモデルをロードしてセットする関数
        /// </summary>
        /// <param name="filename">ファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        Model::Builder& Model::Builder::Load(const std::string& filename,
                                             const std::string& textureDirectory,
                                             bool flip)
        {
            API::Debug().Log("Loading model: " + filename);

            Utility::AssimpParser parser;
            if (!parser.LoadModel(filename, textureDirectory, flip))
            {
                API::Debug().ErrorToMessageBox("Model Load Error: " + filename);
                return *this;
            }

            const auto& assimpVertices  = parser.vertices();
            const auto& assimpIndices   = parser.indices();
            const auto& assimpSubsets   = parser.subsets();
            const auto& assimpMaterials = parser.materials();
            const auto& assimpBones     = parser.bones();
            const auto& boneIndexMap    = parser.boneIndexMap();

            // テクスチャはそのまま保持
            m_desc.loadedTextures = parser.textures();

            // --- ボーンの静的データを蓄積 ---
            for (const auto& [boneName, bd] : assimpBones)
            {
                if (m_desc.bones.find(boneName) == m_desc.bones.end())
                {
                    Bone bone {};
                    bone.name              = boneName;
                    bone.offsetMatrix      = ToMatrix(bd.offsetMatrix);
                    bone.index             = boneIndexMap.at(boneName);
                    m_desc.bones[boneName] = bone;
                }
            }

            // --- 頂点データ構築 ---
            std::vector<Vertex3D> vertices;
            size_t totalVtx = 0;
            for (const auto& mv : assimpVertices)
            {
                totalVtx += mv.size();
            }
            vertices.reserve(totalVtx);
            m_desc.positions.reserve(totalVtx);

            for (const auto& meshVerts : assimpVertices)
            {
                for (const auto& v : meshVerts)
                {
                    Vertex3D vertex {};
                    vertex.position = {-v.pos.x, v.pos.y, -v.pos.z};
                    vertex.normal   = {-v.normal.x, v.normal.y, -v.normal.z};
                    vertex.uv       = {v.texCoord.x, v.texCoord.y};
                    vertex.color    = {v.color.r, v.color.g, v.color.b, v.color.a};
                    for (int i = 0; i < 4; i++)
                    {
                        vertex.boneIndex[i]  = v.boneIndex[i];
                        vertex.boneWeight[i] = v.boneWeight[i];
                    }
                    vertex.boneCount = v.boneCount;
                    vertices.emplace_back(vertex);

                    m_desc.positions.emplace_back(vertex.position);
                }
            }

            // --- インデックスデータ構築 ---
            std::vector<unsigned int> indices;
            size_t totalIdx = 0;
            for (const auto& mi : assimpIndices)
            {
                totalIdx += mi.size();
            }
            indices.reserve(totalIdx);
            for (const auto& meshIdx : assimpIndices)
            {
                for (const auto& idx : meshIdx)
                {
                    indices.emplace_back(idx);
                }
            }

            // --- MeshBuffer 生成 ---
            Resources::MeshBuffer::Description desc {};
            desc.pVertex     = vertices.data();
            desc.vertexSize  = sizeof(Vertex3D);
            desc.vertexCount = static_cast<UINT>(vertices.size());
            desc.pIndex      = indices.data();
            desc.indexSize   = sizeof(unsigned int);
            desc.indexCount  = static_cast<UINT>(indices.size());

            m_desc.pMeshBuffer = std::make_unique<Resources::MeshBuffer>();
            if (const bool result = m_desc.pMeshBuffer->Create(desc); result == false)
            {
                API::Debug().ErrorToMessageBox("Model Load Error (MeshBuffer): " + filename);
                m_desc.pMeshBuffer.reset();
                return *this;
            }

            // --- サブセット構築 ---
            m_desc.subsets.reserve(assimpSubsets.size());
            for (const auto& sub : assimpSubsets)
            {
                Subset subset {};
                subset.vertexBase    = sub.vertexBase;
                subset.vertexNum     = sub.vertexNum;
                subset.indexBase     = sub.indexBase;
                subset.indexNum      = sub.indexNum;
                subset.materialName  = sub.materialName;
                subset.materialIndex = static_cast<unsigned int>(sub.materialIndex);
                m_desc.subsets.emplace_back(subset);
            }

            // --- マテリアルデータ構築 ---
            m_desc.loadedMaterials.reserve(assimpMaterials.size());
            for (const auto& m : assimpMaterials)
            {
                Material::Data mat {};
                mat.ambient       = {m.ambient.r, m.ambient.g, m.ambient.b, m.ambient.a};
                mat.diffuse       = {m.diffuse.r, m.diffuse.g, m.diffuse.b, m.diffuse.a};
                mat.specular      = {m.specular.r, m.specular.g, m.specular.b, m.specular.a};
                mat.emission      = {m.emission.r, m.emission.g, m.emission.b, m.emission.a};
                mat.shininess     = m.shininess;
                mat.textureEnable = m.textureName.empty() ? FALSE : TRUE;

                m_desc.loadedMaterials.emplace_back(mat);
            }

            API::Debug().Log("Model loaded successfully: " + filename);
            return *this;
        }

        /// <summary>
        /// モデルを構築して返す
        /// </summary>
        /// <returns>構築された Model のユニークポインタ</returns>
        std::unique_ptr<Model> Model::Builder::Build()
        {
            if (!m_desc.pMeshBuffer)
            {
                API::Debug().ErrorToMessageBox("Model Build Error (No mesh)");
                return nullptr;
            }

            // ローカル空間のバウンディングボックスをロード時に計算しておく
            DirectX::BoundingBox bounds {};
            if (!m_desc.positions.empty())
            {
                DirectX::BoundingBox::CreateFromPoints(bounds,
                                                       m_desc.positions.size(),
                                                       m_desc.positions.data(),
                                                       sizeof(DirectX::SimpleMath::Vector3));
            }

            for (size_t i = 0; i < m_desc.loadedMaterials.size(); ++i)
            {
                Material::Data matData = m_desc.loadedMaterials[i];

                std::shared_ptr<const Graphics::Assets::TextureAsset> texture;
                if (i < m_desc.loadedTextures.size())
                {
                    texture = m_desc.loadedTextures[i];
                }

                auto mat = std::make_unique<Material>();
                if (const bool result = mat->Create(matData, std::move(texture)); result == false)
                {
                    API::Debug().ErrorToMessageBox(
                        "Model Build Error (Failed to create material for part: " + std::to_string(i) + ")");
                    return {};
                }

                m_desc.materials.emplace_back(std::move(mat));
            }

            Mesh mesh;
            mesh.pMeshBuffer = std::move(m_desc.pMeshBuffer);
            mesh.subsets     = std::move(m_desc.subsets);
            mesh.bounds      = Game::Math::Bounds(bounds.Center, bounds.Extents);

            return std::unique_ptr<Model>(
                new Model(std::move(mesh), std::move(m_desc.materials), std::move(m_desc.bones)));
        }

        /// <summary>
        /// Assimp の行列を DirectX の行列に変換する関数
        /// </summary>
        /// <param name="m">Assimp の行列</param>
        /// <returns>DirectX の行列</returns>
        DSMath::Matrix Model::Builder::ToMatrix(const aiMatrix4x4& m)
        {
            return DSMath::Matrix {
                m.a1,
                m.b1,
                m.c1,
                m.d1,
                m.a2,
                m.b2,
                m.c2,
                m.d2,
                m.a3,
                m.b3,
                m.c3,
                m.d3,
                m.a4,
                m.b4,
                m.c4,
                m.d4,
            };
        }
    }  // namespace Assets
}  // namespace Graphics