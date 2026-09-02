//インクルード=================================================
#include "BoxMesh.h"

#include <array>
#include <utility>

#include "Material.h"
#include "ModelNode.h"
#include "Subset.h"
#include "System/Debug/DebugLogger.h"
#include "game/math/Bounds.h"

namespace
{
    namespace DSMath = DirectX::SimpleMath;

    constexpr float BOX_HALF_SIZE = 0.5f;

    /// <summary>
    /// 1面分の頂点を作成する
    /// </summary>
    void AddFace(std::vector<Graphics::Data::StandardVertex>& vertices,
                 const std::array<DSMath::Vector3, 4>& positions,
                 const DSMath::Vector3& normal)
    {
        constexpr std::array<DSMath::Vector2, 4> uvs = {
            DSMath::Vector2(0.0f, 1.0f),
            DSMath::Vector2(0.0f, 0.0f),
            DSMath::Vector2(1.0f, 0.0f),
            DSMath::Vector2(1.0f, 1.0f),
        };

        for (std::size_t i = 0; i < positions.size(); ++i)
        {
            Graphics::Data::StandardVertex vertex {};
            vertex.position = positions[i];
            vertex.normal   = normal;
            vertex.color    = DSMath::Color(1.0f, 1.0f, 1.0f, 1.0f);
            vertex.uv       = uvs[i];
            vertices.emplace_back(vertex);
        }
    }
}  // namespace

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 原点を中心とする一辺1のボックスメッシュを生成する
        /// </summary>
        /// <param name="outNodes">出力用のノード階層を格納するベクター</param>
        /// <param name="outRootNodeIndex">出力用のルートノードインデックス</param>
        /// <param name="outSubsets">出力用のサブセット情報を格納するベクター</param>
        /// <param name="outMaterials">出力用のマテリアル情報を格納するベクター</param>
        /// <param name="outBounds">出力用のメッシュの境界情報を格納する構造体</param>
        /// <returns>生成に成功したかどうか</returns>
        bool BoxMesh::Create(
            std::vector<Graphics::Data::ModelNode>& outNodes,
            std::size_t& outRootNodeIndex,
            std::vector<Graphics::Data::Subset>& outSubsets,
            std::vector<std::shared_ptr<const Assets::Material>>& outMaterials,
            Game::Math::Bounds& outBounds)
        {
            System::Debug::DebugLogger::Log("Creating box mesh");

            m_vertices.clear();
            m_indices.clear();
            outNodes.clear();
            outRootNodeIndex = Graphics::Data::INVALID_NODE_INDEX;
            outSubsets.clear();
            outMaterials.clear();
            outBounds = Game::Math::Bounds();

            m_vertices.reserve(24);
            m_indices.reserve(36);

            const float h = BOX_HALF_SIZE;

            // 各面で異なる法線とUVを持たせるため、8頂点ではなく面ごとに4頂点を生成する。
            AddFace(m_vertices,
                    {{{-h, -h, -h}, {-h, h, -h}, {h, h, -h}, {h, -h, -h}}},
                    {0.0f, 0.0f, -1.0f});  // 前面
            AddFace(m_vertices,
                    {{{h, -h, h}, {h, h, h}, {-h, h, h}, {-h, -h, h}}},
                    {0.0f, 0.0f, 1.0f});  // 背面
            AddFace(m_vertices,
                    {{{-h, -h, h}, {-h, h, h}, {-h, h, -h}, {-h, -h, -h}}},
                    {-1.0f, 0.0f, 0.0f});  // 左面
            AddFace(m_vertices,
                    {{{h, -h, -h}, {h, h, -h}, {h, h, h}, {h, -h, h}}},
                    {1.0f, 0.0f, 0.0f});  // 右面
            AddFace(m_vertices,
                    {{{-h, h, -h}, {-h, h, h}, {h, h, h}, {h, h, -h}}},
                    {0.0f, 1.0f, 0.0f});  // 上面
            AddFace(m_vertices,
                    {{{-h, -h, h}, {-h, -h, -h}, {h, -h, -h}, {h, -h, h}}},
                    {0.0f, -1.0f, 0.0f});  // 下面

            for (uint32_t face = 0; face < 6; ++face)
            {
                const uint32_t base = face * 4;
                m_indices.emplace_back(base);
                m_indices.emplace_back(base + 1);
                m_indices.emplace_back(base + 2);
                m_indices.emplace_back(base);
                m_indices.emplace_back(base + 2);
                m_indices.emplace_back(base + 3);
            }

            MeshBuffer::Description desc {};
            desc.pVertex     = m_vertices.data();
            desc.vertexSize  = sizeof(Data::StandardVertex);
            desc.vertexCount = static_cast<UINT>(GetVertexCount());
            desc.pIndex      = m_indices.data();
            desc.indexSize   = sizeof(uint32_t);
            desc.indexCount  = static_cast<UINT>(GetIndexCount());

            if (const bool result = m_meshBuffer.Create(desc); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox(
                    "BoxMesh Create Error (MeshBuffer)");
                return false;
            }

            Data::ModelNode rootNode {};
            rootNode.name = "Box";
            outNodes.emplace_back(std::move(rootNode));
            outRootNodeIndex = 0;

            Data::Subset subset {};
            subset.meshName         = "Box";
            subset.materialName     = "DefaultBoxMaterial";
            subset.nodeIndex        = outRootNodeIndex;
            subset.useNodeTransform = true;
            subset.vertexBase       = 0;
            subset.vertexNum        = static_cast<unsigned int>(GetVertexCount());
            subset.indexBase        = 0;
            subset.indexNum         = static_cast<unsigned int>(GetIndexCount());
            subset.materialIndex    = 0;
            outSubsets.emplace_back(std::move(subset));

            Assets::Material::Data materialData {};
            materialData.ambient       = DirectX::SimpleMath::Color(0.2f, 0.2f, 0.2f, 1.0f);
            materialData.diffuse       = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f);
            materialData.specular      = DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
            materialData.emission      = DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
            materialData.shininess     = 0.0f;
            materialData.textureEnable = FALSE;

            auto material = std::make_unique<Assets::Material>();
            if (const bool result = material->Create(materialData); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox(
                    "BoxMesh Create Error (Material)");
                return false;
            }
            outMaterials.emplace_back(std::move(material));

            outBounds = Game::Math::Bounds(
                DirectX::SimpleMath::Vector3::Zero,
                DirectX::SimpleMath::Vector3(h, h, h));

            System::Debug::DebugLogger::Log("BoxMesh created successfully");
            return true;
        }
    }  // namespace Resources
}  // namespace Graphics
