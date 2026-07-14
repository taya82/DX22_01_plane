//インクルード=================================================
#include "MeshRenderer.h"

#include <algorithm>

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
            m_pMesh = std::move(mesh);
            m_subsetLocalMatrices.clear();

            if (!m_pMesh)
            {
                m_localBounds = Game::Math::Bounds();
                return;
            }

            SetMaterials(m_pMesh->materials());

            // サブセットごとの追加変換は、初期状態では何も適用しない
            m_subsetLocalMatrices.assign(
                m_pMesh->subsets().size(),
                DSMath::Matrix::Identity);

            // メッシュのローカル空間でのBoundsを保存
            m_localBounds = m_pMesh->bounds();
        }

        /// <summary>
        /// メッシュ名からサブセットのインデックスを取得する
        /// </summary>
        /// <param name="meshName">検索するメッシュ名</param>
        /// <returns>見つかったサブセットのインデックス</returns>
        std::optional<std::size_t> MeshRenderer::FindSubsetIndex(std::string_view meshName) const
        {
            if (!m_pMesh)
            {
                return std::nullopt;
            }

            const auto& subsets = m_pMesh->subsets();
            for (std::size_t i = 0; i < subsets.size(); ++i)
            {
                if (std::string_view(subsets[i].meshName) == meshName)
                {
                    return i;
                }
            }

            return std::nullopt;
        }

        /// <summary>
        /// メッシュ名に一致するすべてのサブセットのインデックスを取得する
        /// </summary>
        /// <param name="meshName">検索するメッシュ名</param>
        /// <returns>一致したサブセットのインデックス一覧</returns>
        std::vector<std::size_t> MeshRenderer::FindSubsetIndices(std::string_view meshName) const
        {
            std::vector<std::size_t> result;

            if (!m_pMesh)
            {
                return result;
            }

            const auto& subsets = m_pMesh->subsets();
            for (std::size_t i = 0; i < subsets.size(); ++i)
            {
                if (std::string_view(subsets[i].meshName) == meshName)
                {
                    result.emplace_back(i);
                }
            }

            return result;
        }

        /// <summary>
        /// 指定したサブセットへ追加のローカル行列を設定する
        /// </summary>
        /// <param name="subsetIndex">サブセットのインデックス</param>
        /// <param name="matrix">設定するローカル行列</param>
        /// <returns>設定できたかどうか</returns>
        bool MeshRenderer::SetSubsetLocalMatrix(
            std::size_t subsetIndex,
            const DSMath::Matrix& matrix)
        {
            if (subsetIndex >= m_subsetLocalMatrices.size())
            {
                return false;
            }

            m_subsetLocalMatrices[subsetIndex] = matrix;
            return true;
        }

        /// <summary>
        /// メッシュ名に一致するすべてのサブセットへ追加のローカル行列を設定する
        /// </summary>
        /// <param name="meshName">対象のメッシュ名</param>
        /// <param name="matrix">設定するローカル行列</param>
        /// <returns>1つ以上のサブセットへ設定できたかどうか</returns>
        bool MeshRenderer::SetSubsetLocalMatrix(
            std::string_view meshName,
            const DSMath::Matrix& matrix)
        {
            if (!m_pMesh)
            {
                return false;
            }

            bool found = false;
            const auto& subsets = m_pMesh->subsets();

            for (std::size_t i = 0; i < subsets.size(); ++i)
            {
                if (std::string_view(subsets[i].meshName) != meshName)
                {
                    continue;
                }

                m_subsetLocalMatrices[i] = matrix;
                found = true;
            }

            return found;
        }

        /// <summary>
        /// 全サブセットの追加ローカル行列を単位行列へ戻す
        /// </summary>
        void MeshRenderer::ResetSubsetLocalMatrices()
        {
            std::fill(
                m_subsetLocalMatrices.begin(),
                m_subsetLocalMatrices.end(),
                DSMath::Matrix::Identity);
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

            // サブセットに依存しない描画設定
            BeforeDraw();

            const DSMath::Matrix objectWorld = m_pTransform->worldMatrix(false);
            const auto& subsets               = m_pMesh->subsets();

            // --- サブセットごとのワールド行列・マテリアル適用と描画 ---
            for (std::size_t i = 0; i < subsets.size(); ++i)
            {
                const auto& subset = subsets[i];

                // サブセットの追加ローカル変換をGameObjectのワールド変換へ合成する
                const DSMath::Matrix subsetLocal =
                    i < m_subsetLocalMatrices.size()
                        ? m_subsetLocalMatrices[i]
                        : DSMath::Matrix::Identity;

                const DSMath::Matrix subsetWorld = subsetLocal * objectWorld;
                WriteWorldBuffer(subsetWorld);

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
        /// 描画前の共通処理をする内部関数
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
                const std::size_t copyCount = (std::min)(m_boneMatrices.size(), std::size_t(400));
                for (std::size_t i = 0; i < copyCount; ++i)
                {
                    boneMatrix[i] = m_boneMatrices[i];
                }

                BufferWriter::WriteBuffer("BoneBuffer", boneMatrix);
            }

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

        /// <summary>
        /// ワールド行列と逆行列を定数バッファへ書き込む
        /// </summary>
        /// <param name="world">転置前のワールド行列</param>
        void MeshRenderer::WriteWorldBuffer(const DSMath::Matrix& world) const
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            const DSMath::Matrix worldInv = world.Invert();
            DSMath::Matrix data[2] = {
                world.Transpose(),
                worldInv,
            };

            BufferWriter::WriteBuffer("WorldBuffer", data);
        }
    }  // namespace Component
}  // namespace Game
