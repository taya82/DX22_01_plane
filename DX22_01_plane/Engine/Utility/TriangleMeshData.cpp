//インクルード=================================================
#include "TriangleMeshData.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cmath>
#include <limits>
#include <utility>

#include "Engine/System/Debug/Logger.h"

namespace Utility
{
    /// <summary>
    /// 指定されたファイルから三角形メッシュデータを読み込む。
    /// </summary>
    /// <param name="filename">ファイル名</param>
    /// <param name="flip">左手系に変換するかどうか</param>
    /// <param name="unitScale">ファイル単位からゲーム単位への倍率</param>
    /// <param name="output">出力先</param>
    /// <returns>読み込み結果</returns>
    bool LoadTriangleMeshData(const std::string& filename, bool flip, float unitScale, TriangleMeshData& output)
    {
        if (!std::isfinite(unitScale) || unitScale <= 0.0f)
        {
            return false;
        }

        // テクスチャやマテリアルを生成せず、静的な三角形だけを読み込む。
        Assimp::Importer importer;
        unsigned int flags = aiProcess_Triangulate;
        if (flip)
        {
            flags |= aiProcess_ConvertToLeftHanded;
        }

        const aiScene* scene = importer.ReadFile(filename, flags);
        if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
        {
            System::Debug::Logger::Error("LoadTriangleMeshData: ", filename, " ", importer.GetErrorString());
            return false;
        }

        const auto invalid = [&filename]()
        {
            System::Debug::Logger::Error("LoadTriangleMeshData: invalid or unsupported static geometry: ", filename);
            return false;
        };

        namespace Math = DirectX::SimpleMath;
        TriangleMeshData result;
        constexpr auto MAX_COUNT = (std::numeric_limits<uint32_t>::max)();

        // ノードと親の変換だけを一時的に保持する。公開データに階層を持ち込まない。
        std::vector<std::pair<const aiNode*, Math::Matrix>> pending {{scene->mRootNode, Math::Matrix::Identity}};

        while (!pending.empty())
        {
            const auto [node, parentTransform] = pending.back();
            pending.pop_back();

            // Assimpは列ベクトル、SimpleMathは行ベクトルなので転置して変換する。
            const auto& m = node->mTransformation;
            const Math::Matrix localTransform(m.a1, m.b1, m.c1, m.d1, m.a2, m.b2, m.c2, m.d2, m.a3, m.b3, m.c3, m.d3, m.a4, m.b4, m.c4, m.d4);

            const auto transform    = localTransform * parentTransform;
            const float determinant = transform.Determinant();
            if (!std::isfinite(determinant) || determinant == 0.0f || transform._14 != 0.0f || transform._24 != 0.0f || transform._34 != 0.0f
                || transform._44 != 1.0f)
            {
                return invalid();
            }

            // 同じメッシュが複数ノードから参照される場合も、それぞれの配置を反映する。
            for (unsigned int i = 0; i < node->mNumMeshes; ++i)
            {
                if (node->mMeshes[i] >= scene->mNumMeshes)
                {
                    return invalid();
                }

                const aiMesh& mesh = *scene->mMeshes[node->mMeshes[i]];
                if (mesh.HasBones() || mesh.mNumVertices > MAX_COUNT - result.positions.size()
                    || mesh.mNumFaces > (MAX_COUNT - result.indices.size()) / 3)
                {
                    return invalid();
                }

                const auto base = static_cast<uint32_t>(result.positions.size());
                for (unsigned int v = 0; v < mesh.mNumVertices; ++v)
                {
                    const auto& p       = mesh.mVertices[v];
                    const auto position = Math::Vector3::Transform(Math::Vector3(p.x, p.y, p.z), transform) * unitScale;
                    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z))
                    {
                        return invalid();
                    }

                    result.positions.push_back(position);
                }

                for (unsigned int f = 0; f < mesh.mNumFaces; ++f)
                {
                    const auto& face = mesh.mFaces[f];
                    if (face.mNumIndices != 3)
                    {
                        return invalid();
                    }

                    uint32_t triangle[3];
                    for (size_t j = 0; j < 3; ++j)
                    {
                        if (face.mIndices[j] >= mesh.mNumVertices)
                        {
                            return invalid();
                        }
                        triangle[j] = base + face.mIndices[j];
                    }

                    // 鏡映を含むノードでも表面の向きを維持する。
                    if (determinant < 0.0f)
                    {
                        std::swap(triangle[1], triangle[2]);
                    }
                    result.indices.insert(result.indices.end(), triangle, triangle + 3);
                }
            }

            for (unsigned int i = node->mNumChildren; i > 0; --i)
            {
                pending.emplace_back(node->mChildren[i - 1], transform);
            }
        }

        if (result.indices.empty())
        {
            return invalid();
        }

        output = std::move(result);
        return true;
    }
}  // namespace Utility
