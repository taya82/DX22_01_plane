//インクルード=================================================
#include "StaticMesh.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "Engine/Game/Math/Bounds.h"
#include "Engine/Graphics/Assets/AssimpPerse.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Data/ModelNode.h"
#include "Engine/Graphics/Data/Subset.h"
#include "Engine/System/Debug/Logger.h"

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
    [[nodiscard]] std::vector<DSMath::Matrix> CreateInitialGlobalMatrices(const std::vector<Graphics::Data::ModelNode>& nodes)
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

    /// <summary>
    /// 三角形の重心で地形をXZ平面上の区画に分け、区画ごとにインデックスを並べる
    /// </summary>
    /// <param name="vertices">メッシュ全体の頂点</param>
    /// <param name="indices">メッシュ全体のインデックス</param>
    /// <param name="subset">分割対象のサブセット</param>
    /// <param name="divisions">各軸の分割数</param>
    void PartitionGround(const std::vector<Graphics::Data::StandardVertex>& vertices,
                         std::vector<std::uint32_t>& indices,
                         Graphics::Data::Subset& subset,
                         unsigned int divisions)
    {
        if (divisions < 2 || subset.vertexNum == 0 || subset.indexNum == 0 || subset.indexNum % 3 != 0)
        {
            return;
        }

        using DSMath::Vector3;
        struct Cell
        {
            std::vector<std::uint32_t> indices;
            Vector3 minimum;
            Vector3 maximum;
        };

        DirectX::BoundingBox bounds;
        DirectX::BoundingBox::CreateFromPoints(bounds, subset.vertexNum, &vertices[subset.vertexBase].position, sizeof(vertices.front()));
        const auto extent = bounds.Extents;
        if (extent.x <= 0.0f || extent.z <= 0.0f)
        {
            return;
        }

        // 分割が細かすぎると毎フレームの境界判定が増えるため、各軸64区画を上限とする。
        divisions = (std::min)(divisions, 64u);
        std::vector<Cell> cells(divisions * divisions);
        const auto cellIndex = [divisions](float position, float centre, float radius)
        {
            const float t = std::clamp(0.5f + 0.5f * (position - centre) / radius, 0.0f, 1.0f);
            return (std::min)(static_cast<unsigned int>(t * divisions), divisions - 1);
        };

        const auto end = subset.indexBase + subset.indexNum;
        for (auto i = subset.indexBase; i < end; i += 3)
        {
            const auto& a     = vertices[subset.vertexBase + indices[i]].position;
            const auto& b     = vertices[subset.vertexBase + indices[i + 1]].position;
            const auto& c     = vertices[subset.vertexBase + indices[i + 2]].position;
            const auto centre = (a + b + c) / 3.0f;
            auto& cell        = cells[cellIndex(centre.z, bounds.Center.z, extent.z) * divisions + cellIndex(centre.x, bounds.Center.x, extent.x)];

            // 区画の端をまたぐ三角形も、3頂点すべてが境界内に収まるようにする。
            if (cell.indices.empty())
            {
                cell.minimum = cell.maximum = a;
            }
            cell.minimum = Vector3::Min(cell.minimum, Vector3::Min(a, Vector3::Min(b, c)));
            cell.maximum = Vector3::Max(cell.maximum, Vector3::Max(a, Vector3::Max(b, c)));
            cell.indices.insert(cell.indices.end(), indices.begin() + i, indices.begin() + i + 3);
        }

        auto offset = subset.indexBase;
        for (const auto& cell : cells)
        {
            if (!cell.indices.empty())
            {
                std::copy(cell.indices.begin(), cell.indices.end(), indices.begin() + offset);
                const auto count = static_cast<unsigned int>(cell.indices.size());
                const DirectX::BoundingBox box((cell.minimum + cell.maximum) * 0.5f, (cell.maximum - cell.minimum) * 0.5f);
                subset.ranges.push_back({offset, count, box});
                offset += count;
            }
        }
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
        /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
        /// <returns>メッシュの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::MeshBuildResult> StaticMesh::Load(const std::string& filename,
                                                                        const std::string& textureDirectory,
                                                                        bool flip,
                                                                        unsigned int gridDivisions)
        {
            System::Debug::Logger::Log("Loading staticmesh: " + filename);

            Assets::AssimpParser parser;
            if (const bool result = parser.LoadModel(filename, textureDirectory, flip); result == false)
            {
                System::Debug::Logger::ErrorToMessageBox("StaticMesh Load Error: " + filename);
                return std::nullopt;
            }

            const auto& assimpVertices  = parser.GetVertices();
            const auto& assimpIndices   = parser.GetIndices();
            const auto& assimpNodes     = parser.GetNodes();
            const auto& assimpSubsets   = parser.GetSubsets();
            const auto& assimpMaterials = parser.GetMaterials();

            TextureContainer textures = parser.GetTextures();  // テクスチャ情報取得

            m_vertices.clear();
            m_indices.clear();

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

            Graphics::Data::MeshBuildResult buildResult;

            // ノード階層データ作成
            buildResult.nodes.reserve(assimpNodes.size());
            for (const auto& sourceNode : assimpNodes)
            {
                Data::ModelNode node {};
                node.name                  = sourceNode.name;
                node.initialLocalTransform = ToSimpleMathMatrix(sourceNode.initialLocalTransform);
                node.parentIndex           = sourceNode.parentIndex;
                node.childIndices          = sourceNode.childIndices;
                buildResult.nodes.emplace_back(std::move(node));
            }
            buildResult.rootNodeIndex = parser.GetRootNodeIndex();

            // Bounds計算で使用する、初期状態のノードグローバル行列を作成する。
            const std::vector<DirectX::SimpleMath::Matrix> initialGlobalMatrices = CreateInitialGlobalMatrices(buildResult.nodes);

            // サブセットデータ作成
            buildResult.subsets.reserve(assimpSubsets.size());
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
                PartitionGround(m_vertices, m_indices, subset, gridDivisions);
                buildResult.subsets.emplace_back(std::move(subset));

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

                        if (sub.useNodeTransform && sub.nodeIndex < buildResult.nodes.size())
                        {
                            auto& bounds       = buildResult.nodes[sub.nodeIndex].localBounds;
                            const auto minimum = bounds ? DirectX::SimpleMath::Vector3::Min(bounds->GetMin(), position) : position;
                            const auto maximum = bounds ? DirectX::SimpleMath::Vector3::Max(bounds->GetMax(), position) : position;
                            bounds             = Game::Math::Bounds((minimum + maximum) * 0.5f, (maximum - minimum) * 0.5f);
                        }
                    }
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
                System::Debug::Logger::ErrorToMessageBox("StaticMesh Load Error (MeshBuffer): " + filename);
                return std::nullopt;
            }

            // マテリアルデータ作成
            std::vector<Assets::Material::Data> materials {};
            std::vector<Assets::Material::TextureData> textureData {};
            buildResult.materials.reserve(assimpMaterials.size());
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
                    System::Debug::Logger::ErrorToMessageBox("StaticMesh Error (Failed to create material : " + std::to_string(i) + ")");
                    return std::nullopt;
                }

                buildResult.materials.emplace_back(std::move(mat));
            }

            // ローカル空間のバウンディングボックスをロード時に計算しておく
            DirectX::BoundingBox bounds {};
            if (!positions.empty())
            {
                DirectX::BoundingBox::CreateFromPoints(bounds, positions.size(), positions.data(), sizeof(DirectX::SimpleMath::Vector3));
            }
            buildResult.bounds = Game::Math::Bounds(bounds.Center, bounds.Extents);

            System::Debug::Logger::Log("StaticMesh loaded successfully: " + filename);
            return buildResult;
        }
    }  // namespace Resources
}  // namespace Graphics
