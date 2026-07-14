//インクルード=================================================
#include "StaticMesh.h"

#include "Material.h"
#include "Subset.h"
#include "System/Debug/DebugLogger.h"
#include "game/math/Bounds.h"
#include "utility/AssimpPerse.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 静的メッシュをロードする
        /// </summary>
        /// <param name="filename">ファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        /// <param name="outSubsets">出力用のサブセット情報を格納するベクター</param>
        /// <param name="outMaterials">出力用のマテリアル情報を格納するベクター</param>
        /// <param name="outBounds">出力用のメッシュの境界情報を格納する構造体</param>
        /// <returns>ロード成功に成功したかどうか</returns>
        bool StaticMesh::Load(const std::string& filename,
                              const std::string& textureDirectory,
                              bool flip,
                              std::vector<Graphics::Data::Subset>& outSubsets,
                              std::vector<std::shared_ptr<const Assets::Material>>& outMaterials,
                              Game::Math::Bounds& outBounds)
        {
            System::Debug::DebugLogger::Log("Loading staticmesh: " + filename);

            Utility::AssimpParser parser;
            if (const bool result = parser.LoadModel(filename, textureDirectory, flip); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("StaticMesh Load Error: " + filename);
                return false;
            }

            const auto& assimpVertices  = parser.vertices();
            const auto& assimpIndices   = parser.indices();
            const auto& assimpSubsets   = parser.subsets();
            const auto& assimpMaterials = parser.materials();

            TextureContainer textures = parser.textures();  // テクスチャ情報取得

            std::vector<DirectX::SimpleMath::Vector3> positions;

            // 頂点データ作成
            size_t totalVtx = 0;
            for (const auto& mv : assimpVertices)
            {
                totalVtx += mv.size();
            }
            m_vertices.reserve(totalVtx);
            positions.reserve(totalVtx);

            for (const auto& mv : assimpVertices)
            {
                for (auto& v : mv)
                {
                    Data::StandardVertex vertex {};

                    vertex.position = DirectX::SimpleMath::Vector3(v.pos.x, v.pos.y, v.pos.z);
                    vertex.normal   = DirectX::SimpleMath::Vector3(v.normal.x, v.normal.y, v.normal.z);
                    vertex.uv    = DirectX::SimpleMath::Vector2(v.texCoord.x, v.texCoord.y);
                    vertex.color = DirectX::SimpleMath::Color(v.color.r, v.color.g, v.color.b, v.color.a);

                    m_vertices.emplace_back(vertex);

                    positions.emplace_back(vertex.position);
                }
            }

            // インデックスデータ作成
            size_t totalIdx = 0;
            for (const auto& mi : assimpIndices)
            {
                totalIdx += mi.size();
            }
            m_indices.reserve(totalIdx);
            for (const auto& mi : assimpIndices)
            {
                for (auto& index : mi)
                {
                    m_indices.emplace_back(index);
                }
            }

            // MeshBuffer 生成
            Resources::MeshBuffer::Description desc {};
            desc.pVertex     = m_vertices.data();
            desc.vertexSize  = sizeof(Data::StandardVertex);
            desc.vertexCount = static_cast<UINT>(vertexCount());
            desc.pIndex      = m_indices.data();
            desc.indexSize   = sizeof(uint32_t);
            desc.indexCount  = static_cast<UINT>(indexCount());

            if (const bool result = m_meshBuffer.Create(desc); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("StaticMesh Load Error (MeshBuffer): " + filename);
                return false;
            }

            // サブセットデータ作成
            outSubsets.reserve(assimpSubsets.size());
            for (const auto& sub : assimpSubsets)
            {
                Data::Subset subset {};
                subset.meshName      = sub.meshName;       // メッシュ名
                subset.materialName  = sub.materialName;   // マテリアル名
                subset.vertexBase    = sub.vertexBase;     // 頂点の開始位置
                subset.vertexNum     = sub.vertexNum;      // サブセット内の頂点数
                subset.indexBase     = sub.indexBase;      // インデックスの開始位置
                subset.indexNum      = sub.indexNum;       // サブセット内のインデックス数
                subset.materialIndex = sub.materialIndex;  // マテリアル配列のインデックス
                outSubsets.emplace_back(subset);
            }

            // マテリアルデータ作成
            std::vector<Assets::Material::Data> materials {};
            std::vector<Assets::Material::TextureData> textureData {};
            outMaterials.reserve(assimpMaterials.size());
            textureData.reserve(assimpMaterials.size());
            for (size_t i = 0; i < assimpMaterials.size(); ++i)
            {
                Assets::Material::Data data {};
                data.ambient = DirectX::SimpleMath::Color(assimpMaterials[i].ambient.r,
                                                          assimpMaterials[i].ambient.g,
                                                          assimpMaterials[i].ambient.b,
                                                          assimpMaterials[i].ambient.a);
                data.diffuse = DirectX::SimpleMath::Color(assimpMaterials[i].diffuse.r,
                                                          assimpMaterials[i].diffuse.g,
                                                          assimpMaterials[i].diffuse.b,
                                                          assimpMaterials[i].diffuse.a);

                data.specular = DirectX::SimpleMath::Color(assimpMaterials[i].specular.r,
                                                           assimpMaterials[i].specular.g,
                                                           assimpMaterials[i].specular.b,
                                                           assimpMaterials[i].specular.a);
                data.emission = DirectX::SimpleMath::Color(assimpMaterials[i].emission.r,
                                                           assimpMaterials[i].emission.g,
                                                           assimpMaterials[i].emission.b,
                                                           assimpMaterials[i].emission.a);

                data.shininess = assimpMaterials[i].shininess;

                if (assimpMaterials[i].textureName.empty())
                {
                    data.textureEnable = FALSE;
                    textureData.emplace_back(Assets::Material::TextureData {});
                }
                else
                {
                    data.textureEnable = TRUE;

                    Assets::Material::TextureData texData {textures[i], assimpMaterials[i].textureName};
                    textureData.emplace_back(std::move(texData));
                }

                materials.emplace_back(data);
            }

            for (size_t i = 0; i < materials.size(); ++i)
            {
                Assets::Material::Data matData = materials[i];

                auto mat = std::make_unique<Assets::Material>();
                if (const bool result = mat->Create(matData, std::move(textureData[i])); result == false)
                {
                    System::Debug::DebugLogger::ErrorToMessageBox(
                        "StaticMesh Error (Failed to create material : " + std::to_string(i) + ")");
                    return false;
                }

                outMaterials.emplace_back(std::move(mat));
            }

            // ローカル空間のバウンディングボックスをロード時に計算しておく
            outBounds = Game::Math::Bounds();
            DirectX::BoundingBox bounds {};
            if (!positions.empty())
            {
                DirectX::BoundingBox::CreateFromPoints(bounds,
                                                       positions.size(),
                                                       positions.data(),
                                                       sizeof(DirectX::SimpleMath::Vector3));
            }
            outBounds = Game::Math::Bounds(bounds.Center, bounds.Extents);

            System::Debug::DebugLogger::Log("StaticMesh loaded successfully: " + filename);

            return true;
        }
    }  // namespace Resources
}  // namespace Graphics