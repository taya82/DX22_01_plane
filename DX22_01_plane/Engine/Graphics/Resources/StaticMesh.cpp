//インクルード=================================================
#include "StaticMesh.h"

#include <DirectXCollision.h>
#include <algorithm>
#include <cstdint>
#include <vector>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Data/Subset.h"
#include "Engine/System/Debug/Logger.h"

namespace
{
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

        struct Cell
        {
            std::vector<std::uint32_t> indices;
            Common::Math::Vector3 minimum;
            Common::Math::Vector3 maximum;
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
            cell.minimum = Common::Math::Vector3::Min(cell.minimum, Common::Math::Vector3::Min(a, Common::Math::Vector3::Min(b, c)));
            cell.maximum = Common::Math::Vector3::Max(cell.maximum, Common::Math::Vector3::Max(a, Common::Math::Vector3::Max(b, c)));
            cell.indices.insert(cell.indices.end(), indices.begin() + i, indices.begin() + i + 3);
        }

        auto offset = subset.indexBase;
        for (const auto& cell : cells)
        {
            if (!cell.indices.empty())
            {
                std::copy(cell.indices.begin(), cell.indices.end(), indices.begin() + offset);
                const auto count = static_cast<unsigned int>(cell.indices.size());
                const Common::Math::Bounds box((cell.minimum + cell.maximum) * 0.5f, (cell.maximum - cell.minimum) * 0.5f);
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
        /// バイナリメッシュを読み込み、描画用のバッファを生成する
        /// </summary>
        /// <param name="filename">ファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="gridDivisions">未分割の地形に適用する各軸の分割数。0の場合は分割しない</param>
        /// <returns>メッシュの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::MeshBuildResult> StaticMesh::Load(const std::string& filename,
                                                                        const std::string& textureDirectory,
                                                                        unsigned int gridDivisions)
        {
            System::Debug::Logger::Log("Loading staticmesh: " + filename);

            auto buildResult = LoadBinary(filename, textureDirectory);
            if (!buildResult)
            {
                return std::nullopt;
            }

            // 物理と共有する地形では元の三角形順をファイルに残し、描画用の配列だけを並べ替える。
            // ModelConverterで分割済みのメッシュは保存済みの区画をそのまま使う。
            if (gridDivisions >= 2)
            {
                for (auto& subset : buildResult->subsets)
                {
                    if (subset.ranges.empty() && subset.useNodeTransform)
                    {
                        PartitionGround(m_vertices, m_indices, subset, gridDivisions);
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

            System::Debug::Logger::Log("StaticMesh loaded successfully: " + filename);
            return buildResult;
        }
    }  // namespace Resources
}  // namespace Graphics
