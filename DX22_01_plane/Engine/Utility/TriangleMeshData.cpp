//インクルード=================================================
#include "TriangleMeshData.h"

#include <cmath>
#include <limits>
#include <utility>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Data/BinaryMeshData.h"
#include "Engine/System/Debug/Logger.h"

namespace Utility
{
    namespace
    {
        constexpr auto MAX_COUNT = (std::numeric_limits<uint32_t>::max)();

        /// <summary>
        /// 衝突メッシュに適用できるアフィン変換かどうかを判定する
        /// </summary>
        /// <param name="transform">ノードのグローバル行列</param>
        /// <param name="determinant">グローバル行列の行列式</param>
        /// <returns>適用できる場合はtrue</returns>
        [[nodiscard]] bool IsValidTransform(const Common::Math::Matrix& transform, float determinant)
        {
            return std::isfinite(determinant) && determinant != 0.0f && transform._14 == 0.0f && transform._24 == 0.0f && transform._34 == 0.0f
                   && transform._44 == 1.0f;
        }

        /// <summary>
        /// 初期ノード変換と単位変換を適用して三角形データを生成する
        /// </summary>
        /// <param name="data">検証済みのバイナリメッシュデータ</param>
        /// <param name="unitScale">ファイル単位からゲーム単位への倍率</param>
        /// <param name="output">初期ノード変換と単位変換を適用した三角形データの格納先</param>
        /// <returns>生成に成功した場合はtrue</returns>
        [[nodiscard]] bool CreateTriangleMeshData(const Graphics::Data::BinaryMeshData& data, float unitScale, TriangleMeshData& output)
        {
            // 親ノードから順に初期グローバル行列を計算する。
            std::vector<Common::Math::Matrix> transforms;
            transforms.reserve(data.nodes.size());
            for (const auto& node : data.nodes)
            {
                const Common::Math::Matrix local(node.localTransform.data());
                const auto transform = node.parentIndex == MeshFormat::INVALID_INDEX ? local : local * transforms[node.parentIndex];
                if (!IsValidTransform(transform, transform.Determinant()))
                {
                    return false;
                }
                transforms.push_back(transform);
            }

            TriangleMeshData result;
            result.positions.reserve(data.vertices.size());
            result.indices.reserve(data.indices.size());
            for (const auto& subset : data.subsets)
            {
                // ノードから参照されないメッシュは衝突形状に含めない。
                if (subset.nodeIndex == MeshFormat::INVALID_INDEX)
                {
                    continue;
                }

                const auto& mesh = data.meshes[subset.meshIndex];
                if (mesh.boneCount != 0 || mesh.vertexCount > MAX_COUNT - result.positions.size()
                    || mesh.indexCount > MAX_COUNT - result.indices.size())
                {
                    return false;
                }

                const auto& transform = transforms[subset.nodeIndex];
                const bool mirrored   = transform.Determinant() < 0.0f;
                const auto base       = static_cast<uint32_t>(result.positions.size());
                for (uint32_t v = 0; v < mesh.vertexCount; ++v)
                {
                    const auto position = Common::Math::Vector3::Transform(data.vertices[mesh.vertexBase + v].position, transform) * unitScale;
                    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z))
                    {
                        return false;
                    }
                    result.positions.push_back(position);
                }

                // 鏡映を含むノードでは三角形の頂点順を反転し、表面の向きを維持する。
                for (uint32_t i = mesh.indexBase; i < mesh.indexBase + mesh.indexCount; i += 3)
                {
                    result.indices.push_back(base + data.indices[i]);
                    result.indices.push_back(base + data.indices[i + (mirrored ? 2 : 1)]);
                    result.indices.push_back(base + data.indices[i + (mirrored ? 1 : 2)]);
                }
            }

            if (result.indices.empty())
            {
                return false;
            }

            output = std::move(result);
            return true;
        }
    }  // namespace

    /// <summary>
    /// バイナリメッシュから衝突判定用の三角形データを読み込む
    /// </summary>
    /// <param name="filename">メッシュファイルのパス</param>
    /// <param name="unitScale">ファイル単位からゲーム単位への倍率</param>
    /// <param name="output">三角形データの格納先</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadTriangleMeshData(const std::string& filename, float unitScale, TriangleMeshData& output)
    {
        if (!std::isfinite(unitScale) || unitScale <= 0.0f)
        {
            return false;
        }

        const auto data = Graphics::Data::LoadBinaryMesh(filename);
        if (!data)
        {
            return false;
        }

        if (!CreateTriangleMeshData(*data, unitScale, output))
        {
            System::Debug::Logger::Error("LoadTriangleMeshData: invalid binary collision mesh: ", filename);
            return false;
        }

        return true;
    }
}  // namespace Utility
