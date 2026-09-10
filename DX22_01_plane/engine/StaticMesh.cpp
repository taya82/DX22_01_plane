//インクルード=================================================
#include "StaticMesh.h"

#include <utility>

#include "Material.h"
#include "ModelNode.h"
#include "Subset.h"
#include "System/Debug/DebugLogger.h"
#include "game/math/Bounds.h"
#include "utility/AssimpPerse.h"

namespace
{
    namespace DSMath = DirectX::SimpleMath;

    /// <summary>
    /// Assimpの行列をSimpleMathの行列へ変換する
    /// </summary>
    /// <param name="matrix">変換するAssimp行列</param>
    /// <returns>SimpleMath形式へ変換した行列</returns>
    [[nodiscard]] DSMath::Matrix ToSimpleMathMatrix(const aiMatrix4x4& matrix)
    {
        // Assimpは列ベクトル、SimpleMathは行ベクトルとして扱うため転置して格納する。
        return DSMath::Matrix(matrix.a1,
                              matrix.b1,
                              matrix.c1,
                              matrix.d1,
                              matrix.a2,
                              matrix.b2,
                              matrix.c2,
                              matrix.d2,
                              matrix.a3,
                              matrix.b3,
                              matrix.c3,
                              matrix.d3,
                              matrix.a4,
                              matrix.b4,
                              matrix.c4,
                              matrix.d4);
    }

    /// <summary>
    /// 初期ローカル行列と親子関係から、各ノードの初期グローバル行列を計算する
    /// </summary>
    /// <param name="nodes">モデル内のノード階層</param>
    /// <returns>ノードごとの初期グローバル行列</returns>
    [[nodiscard]] std::vector<DSMath::Matrix> CreateInitialGlobalMatrices(
        const std::vector<Graphics::Data::ModelNode>& nodes)
    {
        std::vector<DSMath::Matrix> globalMatrices(nodes.size(), DSMath::Matrix::Identity);

        // AssimpParserは親ノードを子ノードより先に登録するため、
        // 先頭から順番に計算すれば親のグローバル行列を参照できる。
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            const auto& node = nodes[i];

            if (node.parentIndex == Graphics::Data::INVALID_NODE_INDEX)
            {
                globalMatrices[i] = node.initialLocalTransform;
                continue;
            }

            if (node.parentIndex >= i)
            {
                // 不正な親インデックスの場合は、現在ノードのローカル行列だけを使用する。
                globalMatrices[i] = node.initialLocalTransform;
                continue;
            }

            // SimpleMathの行ベクトル方式では、ローカル変換の後ろに親変換を掛ける。
            globalMatrices[i] = node.initialLocalTransform * globalMatrices[node.parentIndex];
        }

        return globalMatrices;
    }
}  // namespace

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
        /// <param name="outNodes">出力用のノード階層を格納するベクター</param>
        /// <param name="outRootNodeIndex">出力用のルートノードインデックス</param>
        /// <param name="outSubsets">出力用のサブセット情報を格納するベクター</param>
        /// <param name="outMaterials">出力用のマテリアル情報を格納するベクター</param>
        /// <param name="outBounds">出力用のメッシュの境界情報を格納する構造体</param>
        /// <returns>ロード成功に成功したかどうか</returns>
        bool StaticMesh::Load(const std::string& filename,
                              const std::string& textureDirectory,
                              bool flip,
                              std::vector<Graphics::Data::ModelNode>& outNodes,
                              std::size_t& outRootNodeIndex,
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

            const auto& assimpVertices  = parser.GetVertices();
            const auto& assimpIndices   = parser.GetIndices();
            const auto& assimpNodes     = parser.GetNodes();
            const auto& assimpSubsets   = parser.GetSubsets();
            const auto& assimpMaterials = parser.GetMaterials();

            TextureContainer textures = parser.GetTextures();  // テクスチャ情報取得

            m_vertices.clear();
            m_indices.clear();
            outNodes.clear();
            outRootNodeIndex = Graphics::Data::INVALID_NODE_INDEX;
            outSubsets.clear();
            outMaterials.clear();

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
                for (const auto& v : mv)
                {
                    Data::StandardVertex vertex {};

                    vertex.position = DirectX::SimpleMath::Vector3(v.pos.x, v.pos.y, v.pos.z);
                    vertex.normal   = DirectX::SimpleMath::Vector3(v.normal.x, v.normal.y, v.normal.z);
                    vertex.uv       = DirectX::SimpleMath::Vector2(v.texCoord.x, v.texCoord.y);
                    vertex.color    = DirectX::SimpleMath::Color(v.color.r, v.color.g, v.color.b, v.color.a);

                    // ノード変換はModelNode側で描画時に適用するため、
                    // 頂点はメッシュローカル空間のまま保持する。
                    m_vertices.emplace_back(vertex);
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
                for (const auto index : mi)
                {
                    m_indices.emplace_back(index);
                }
            }

            // MeshBuffer 生成
            Resources::MeshBuffer::Description desc {};
            desc.pVertex     = m_vertices.data();
            desc.vertexSize  = sizeof(Data::StandardVertex);
            desc.vertexCount = static_cast<UINT>(GetVertexCount());
            desc.pIndex      = m_indices.data();
            desc.indexSize   = sizeof(uint32_t);
            desc.indexCount  = static_cast<UINT>(GetIndexCount());

            if (const bool result = m_meshBuffer.Create(desc); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("StaticMesh Load Error (MeshBuffer): " + filename);
                return false;
            }

            // ノード階層データ作成
            outNodes.reserve(assimpNodes.size());
            for (const auto& sourceNode : assimpNodes)
            {
                Data::ModelNode node {};
                node.name                  = sourceNode.name;
                node.initialLocalTransform = ToSimpleMathMatrix(sourceNode.initialLocalTransform);
                node.parentIndex           = sourceNode.parentIndex;
                node.childIndices          = sourceNode.childIndices;
                outNodes.emplace_back(std::move(node));
            }
            outRootNodeIndex = parser.GetRootNodeIndex();

            // Bounds計算で使用する、初期状態のノードグローバル行列を作成する。
            const std::vector<DirectX::SimpleMath::Matrix> initialGlobalMatrices =
                CreateInitialGlobalMatrices(outNodes);

            // サブセットデータ作成
            outSubsets.reserve(assimpSubsets.size());
            for (const auto& sub : assimpSubsets)
            {
                Data::Subset subset {};
                subset.meshName         = sub.meshName;          // メッシュ名
                subset.materialName     = sub.materialName;      // マテリアル名
                subset.nodeIndex        = sub.nodeIndex;         // 所属ノードのインデックス
                subset.useNodeTransform = sub.useNodeTransform;  // ノード変換を適用するかどうか
                subset.vertexBase       = sub.vertexBase;        // 頂点の開始位置
                subset.vertexNum        = sub.vertexNum;         // サブセット内の頂点数
                subset.indexBase        = sub.indexBase;         // インデックスの開始位置
                subset.indexNum         = sub.indexNum;          // サブセット内のインデックス数
                subset.materialIndex    = sub.materialIndex;     // マテリアル配列のインデックス
                outSubsets.emplace_back(subset);

                // Boundsだけは、初期ノード階層を適用したモデル空間上の位置から計算する。
                DirectX::SimpleMath::Matrix initialNodeGlobal = DirectX::SimpleMath::Matrix::Identity;

                if (sub.useNodeTransform && sub.nodeIndex < initialGlobalMatrices.size())
                {
                    initialNodeGlobal = initialGlobalMatrices[sub.nodeIndex];
                }

                const size_t vertexBegin = static_cast<size_t>(sub.vertexBase);
                const size_t vertexEnd   = vertexBegin + static_cast<size_t>(sub.vertexNum);

                if (vertexEnd <= m_vertices.size())
                {
                    for (size_t vertexIndex = vertexBegin; vertexIndex < vertexEnd; ++vertexIndex)
                    {
                        const auto& position = m_vertices[vertexIndex].position;
                        positions.emplace_back(DirectX::SimpleMath::Vector3::Transform(position, initialNodeGlobal));

                        if (sub.useNodeTransform && sub.nodeIndex < outNodes.size())
                        {
                            auto& bounds = outNodes[sub.nodeIndex].localBounds;
                            const auto minimum = bounds ? DirectX::SimpleMath::Vector3::Min(bounds->GetMin(), position) : position;
                            const auto maximum = bounds ? DirectX::SimpleMath::Vector3::Max(bounds->GetMax(), position) : position;
                            bounds = Game::Math::Bounds((minimum + maximum) * 0.5f, (maximum - minimum) * 0.5f);
                        }
                    }
                }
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
