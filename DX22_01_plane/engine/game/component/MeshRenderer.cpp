//インクルード=================================================
#include "MeshRenderer.h"

#include "Transform.h"
#include "engine/BufferWriter.h"
#include "engine/Material.h"
#include "engine/MeshAsset.h"
#include "engine/Subset.h"
#include "engine/system/render/RenderSystem.h"

// API
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;
namespace Render = System::Render;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 初期化
        /// </summary>
        void MeshRenderer::Initialize()
        {
            Renderer::Initialize();
        }

        /// <summary>
        /// メッシュをセットする
        /// </summary>
        /// <param name="mesh">参照するメッシュの情報</param>
        void MeshRenderer::SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh)
        {
            if (!mesh)
            {
                m_localBounds = Game::Math::Bounds();  // メッシュがない場合はBoundsを初期化
                return;
            }

            m_pMesh = mesh;

            SetMaterials(m_pMesh->materials());

            // メッシュのローカル空間でのBoundsを保存
            m_localBounds = m_pMesh->bounds();
        }

        /// <summary>
        /// メッシュを描画する
        /// </summary>
        void MeshRenderer::Draw()
        {
            // メッシュがなければ描画できない
            if (!m_pMesh || !m_pTransform)
            {
                return;
            }

            // 描画前の処理
            BeforeDraw();

            // --- サブセットごとのマテリアル適用と描画 ---
            for (const auto& subset : m_pMesh->subsets())
            {
                // マテリアル（シェーダーとテクスチャ等）のセット
                if (subset.materialIndex < m_materials.size() && m_materials[subset.materialIndex])
                {
                    m_materials[subset.materialIndex]->Bind();
                }

                // 描画実行
                Render::RenderSystem::deviceContext()->DrawIndexed(
                    subset.indexNum,     // 描画するインデックス数
                    subset.indexBase,    // 最初のインデックスバッファの位置
                    subset.vertexBase);  // 頂点バッファの最初の要素番号
            }
        }

        /// <summary>
        /// 描画前の処理をする内部関数
        /// </summary>
        void MeshRenderer::BeforeDraw()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // --- UV行列を定数バッファに書き込む ---
            BufferWriter::WriteBuffer("TextureBuffer", m_uvMatrix);

            // --- ボーン行列を定数バッファに書き込む ---
            if (!m_boneMatrices.empty())
            {
                std::vector<DSMath::Matrix> boneMatrix(400);
                size_t copyCount = (std::min)(m_boneMatrices.size(), size_t(400));
                for (size_t i = 0; i < copyCount; i++)
                {
                    boneMatrix[i] = m_boneMatrices[i];
                }

                BufferWriter::WriteBuffer("BoneBuffer", boneMatrix);
            }

            // --- ワールドの行列と逆転置行列を定数バッファに書き込む ---
            DSMath::Matrix world    = m_pTransform->worldMatrix(true);
            DSMath::Matrix worldInv = m_pTransform->worldMatrix(false).Invert();
            DSMath::Matrix data[2]  = {world, worldInv};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            // --- メッシュのセット ---
            API::Mesh().Bind(m_pMesh);

            // --- シェーダーのセット ---
            for (const auto& shader : m_shaders)
            {
                if (shader)
                {
                    API::Shader().Bind(shader);
                }
            }
        }
    }  // namespace Component
}  // namespace Game