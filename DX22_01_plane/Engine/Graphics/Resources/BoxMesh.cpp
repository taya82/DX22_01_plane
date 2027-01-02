//インクルード=================================================
#include "BoxMesh.h"

#include <array>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Data/ModelNode.h"
#include "Engine/Graphics/Data/Subset.h"
#include "Engine/System/Debug/Logger.h"

namespace
{
    constexpr float BOX_HALF_SIZE = 0.5f;

    /// <summary>
    /// 1面分の頂点を作成する
    /// </summary>
    void AddFace(std::vector<Graphics::Data::StandardVertex>& vertices,
                 const std::array<Common::Math::Vector3, 4>& positions,
                 const Common::Math::Vector3& normal)
    {
        constexpr std::array<Common::Math::Vector2, 4> uvs = {
            Common::Math::Vector2(0.0f, 1.0f),
            Common::Math::Vector2(0.0f, 0.0f),
            Common::Math::Vector2(1.0f, 0.0f),
            Common::Math::Vector2(1.0f, 1.0f),
        };

        for (std::size_t i = 0; i < positions.size(); ++i)
        {
            Graphics::Data::StandardVertex vertex {};
            vertex.position = positions[i];
            vertex.normal   = normal;
            vertex.color    = Common::Math::Color(1.0f, 1.0f, 1.0f, 1.0f);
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
        /// <returns>メッシュの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::MeshBuildResult> BoxMesh::Create()
        {
            System::Debug::Logger::Log("Creating box mesh");

            m_vertices.clear();
            m_indices.clear();

            m_vertices.reserve(24);
            m_indices.reserve(36);

            const float h = BOX_HALF_SIZE;

            // 各面で異なる法線とUVを持たせるため、8頂点ではなく面ごとに4頂点を生成する。
            AddFace(m_vertices, {{{-h, -h, -h}, {-h, h, -h}, {h, h, -h}, {h, -h, -h}}}, {0.0f, 0.0f, -1.0f});  // 前面
            AddFace(m_vertices, {{{h, -h, h}, {h, h, h}, {-h, h, h}, {-h, -h, h}}}, {0.0f, 0.0f, 1.0f});       // 背面
            AddFace(m_vertices, {{{-h, -h, h}, {-h, h, h}, {-h, h, -h}, {-h, -h, -h}}}, {-1.0f, 0.0f, 0.0f});  // 左面
            AddFace(m_vertices, {{{h, -h, -h}, {h, h, -h}, {h, h, h}, {h, -h, h}}}, {1.0f, 0.0f, 0.0f});       // 右面
            AddFace(m_vertices, {{{-h, h, -h}, {-h, h, h}, {h, h, h}, {h, h, -h}}}, {0.0f, 1.0f, 0.0f});       // 上面
            AddFace(m_vertices, {{{-h, -h, h}, {-h, -h, -h}, {h, -h, -h}, {h, -h, h}}}, {0.0f, -1.0f, 0.0f});  // 下面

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
                System::Debug::Logger::ErrorToMessageBox("BoxMesh Create Error (MeshBuffer)");
                return std::nullopt;
            }

            Graphics::Data::MeshBuildResult buildResult;

            Data::ModelNode rootNode {};
            rootNode.name = "Box";
            buildResult.nodes.emplace_back(std::move(rootNode));
            buildResult.rootNodeIndex = 0;

            Data::Subset subset {};
            subset.meshName         = "Box";
            subset.materialName     = "DefaultBoxMaterial";
            subset.nodeIndex        = buildResult.rootNodeIndex;
            subset.useNodeTransform = true;
            subset.vertexBase       = 0;
            subset.vertexNum        = static_cast<unsigned int>(GetVertexCount());
            subset.indexBase        = 0;
            subset.indexNum         = static_cast<unsigned int>(GetIndexCount());
            subset.materialIndex    = 0;
            buildResult.subsets.emplace_back(std::move(subset));

            Assets::Material::Data materialData {};
            materialData.ambient       = Common::Math::Color(0.2f, 0.2f, 0.2f, 1.0f);
            materialData.diffuse       = Common::Math::Color(1.0f, 1.0f, 1.0f, 1.0f);
            materialData.specular      = Common::Math::Color(0.0f, 0.0f, 0.0f, 1.0f);
            materialData.emission      = Common::Math::Color(0.0f, 0.0f, 0.0f, 1.0f);
            materialData.shininess     = 0.0f;
            materialData.textureEnable = FALSE;

            auto material = std::make_unique<Assets::Material>();
            if (const bool result = material->Create(materialData); result == false)
            {
                System::Debug::Logger::ErrorToMessageBox("BoxMesh Create Error (Material)");
                return std::nullopt;
            }
            buildResult.materials.emplace_back(std::move(material));

            buildResult.bounds = Common::Math::Bounds(Common::Math::Vector3::Zero, Common::Math::Vector3(h, h, h));

            System::Debug::Logger::Log("BoxMesh created successfully");
            return buildResult;
        }
    }  // namespace Resources
}  // namespace Graphics
