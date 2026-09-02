//インクルード=================================================
#include "MeshRenderer.h"

#include <algorithm>

#include "Transform.h"
#include "engine/BufferWriter.h"
#include "engine/Material.h"
#include "engine/MeshAsset.h"
#include "engine/ModelNode.h"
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
        /// メッシュを描画する
        /// </summary>
        void MeshRenderer::Draw()
        {
            // メッシュがなければ描画できない
            if (!m_pMesh || !m_pTransform)
            {
                return;
            }

            BeforeDraw();
            UpdateNodeMatrices();

            const DSMath::Matrix objectWorld = m_pTransform->GetWorldMatrix(false);
            const auto& subsets              = m_pMesh->GetSubsets();

            // --- サブセットごとのワールド行列・マテリアル適用と描画 ---
            for (const auto& subset : subsets)
            {
                DSMath::Matrix nodeGlobal = DSMath::Matrix::Identity;

                // 静的メッシュは、所属ノードの現在グローバル行列を使用して
                // メッシュローカル空間からモデル空間へ配置する。
                if (subset.useNodeTransform &&
                    subset.nodeIndex < m_nodeGlobalMatrices.size())
                {
                    nodeGlobal = m_nodeGlobalMatrices[subset.nodeIndex];
                }

                const DSMath::Matrix subsetWorld =
                    nodeGlobal * objectWorld;
                WriteWorldBuffer(subsetWorld);

                // マテリアル（シェーダーとテクスチャ等）のセット
                if (subset.materialIndex < m_materials.size() && m_materials[subset.materialIndex])
                {
                    m_materials[subset.materialIndex]->Bind();
                }

                // 描画実行
                Render::RenderSystem::GetDeviceContext()->DrawIndexed(
                    subset.indexNum,     // 描画するインデックス数
                    subset.indexBase,    // 最初のインデックスバッファの位置
                    subset.vertexBase);  // 頂点バッファの最初の要素番号
            }
        }

        /// <summary>
        /// ノード名からノードのインデックスを取得する
        /// </summary>
        /// <param name="nodeName">検索するノード名</param>
        /// <returns>見つかったノードのインデックス</returns>
        std::optional<std::size_t> MeshRenderer::FindNodeIndex(std::string_view nodeName) const
        {
            if (!m_pMesh)
            {
                return std::nullopt;
            }

            const auto& nodes = m_pMesh->GetNodes();
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                if (std::string_view(nodes[i].name) == nodeName)
                {
                    return i;
                }
            }

            return std::nullopt;
        }

        /// <summary>
        /// ノード名に一致するすべてのノードのインデックスを取得する
        /// </summary>
        /// <param name="nodeName">検索するノード名</param>
        /// <returns>一致したノードのインデックス一覧</returns>
        std::vector<std::size_t> MeshRenderer::FindNodeIndices(std::string_view nodeName) const
        {
            std::vector<std::size_t> result;

            if (!m_pMesh)
            {
                return result;
            }

            const auto& nodes = m_pMesh->GetNodes();
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                if (std::string_view(nodes[i].name) == nodeName)
                {
                    result.emplace_back(i);
                }
            }

            return result;
        }

        /// <summary>
        /// 全ノードの追加ローカル行列を単位行列へ戻す
        /// </summary>
        void MeshRenderer::ResetNodeLocalMatrices()
        {
            std::fill(m_nodeLocalMatrices.begin(), m_nodeLocalMatrices.end(), DSMath::Matrix::Identity);
        }

        /// <summary>
        /// メッシュをセットする
        /// </summary>
        /// <param name="mesh">参照するメッシュの情報</param>
        void MeshRenderer::SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh)
        {
            m_pMesh = std::move(mesh);
            m_nodeLocalMatrices.clear();
            m_nodeGlobalMatrices.clear();

            if (!m_pMesh)
            {
                m_localBounds = Game::Math::Bounds();
                return;
            }

            SetMaterials(m_pMesh->GetMaterials());

            // ノードごとの追加変換は、初期状態では何も適用しない。
            const std::size_t nodeCount = m_pMesh->GetNodes().size();
            m_nodeLocalMatrices.assign(
                nodeCount,
                DSMath::Matrix::Identity);
            m_nodeGlobalMatrices.assign(
                nodeCount,
                DSMath::Matrix::Identity);

            // メッシュのローカル空間でのBoundsを保存
            m_localBounds = m_pMesh->GetBounds();
        }

        /// <summary>
        /// 指定したノードへ追加のローカル行列を設定する
        /// </summary>
        /// <param name="nodeIndex">ノードのインデックス</param>
        /// <param name="matrix">設定するローカル行列</param>
        /// <returns>設定できたかどうか</returns>
        bool MeshRenderer::SetNodeLocalMatrix(
            std::size_t nodeIndex,
            const DSMath::Matrix& matrix)
        {
            if (nodeIndex >= m_nodeLocalMatrices.size())
            {
                return false;
            }

            m_nodeLocalMatrices[nodeIndex] = matrix;
            return true;
        }

        /// <summary>
        /// ノード名に一致するすべてのノードへ追加のローカル行列を設定する
        /// </summary>
        /// <param name="nodeName">対象のノード名</param>
        /// <param name="matrix">設定するローカル行列</param>
        /// <returns>1つ以上のノードへ設定できたかどうか</returns>
        bool MeshRenderer::SetNodeLocalMatrix(
            std::string_view nodeName,
            const DSMath::Matrix& matrix)
        {
            if (!m_pMesh)
            {
                return false;
            }

            bool found = false;
            const auto& nodes = m_pMesh->GetNodes();

            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                if (std::string_view(nodes[i].name) != nodeName)
                {
                    continue;
                }

                m_nodeLocalMatrices[i] = matrix;
                found = true;
            }

            return found;
        }

        /// <summary>
        /// ノードの初期ローカル行列と追加ローカル行列から現在グローバル行列を更新する
        /// </summary>
        void MeshRenderer::UpdateNodeMatrices()
        {
            if (!m_pMesh)
            {
                return;
            }

            const auto& nodes = m_pMesh->GetNodes();
            if (m_nodeLocalMatrices.size() != nodes.size() ||
                m_nodeGlobalMatrices.size() != nodes.size())
            {
                return;
            }

            // AssimpParserは親ノードを子ノードより先に登録するため、
            // 先頭から順番に計算すれば親の現在グローバル行列を参照できる。
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                const auto& node = nodes[i];

                // 追加変換をノード自身のローカル空間で適用した後、
                // モデルファイル内の初期ローカル変換を適用する。
                const DSMath::Matrix currentLocal =
                    m_nodeLocalMatrices[i] * node.initialLocalTransform;

                if (node.parentIndex == Graphics::Data::INVALID_NODE_INDEX)
                {
                    m_nodeGlobalMatrices[i] = currentLocal;
                    continue;
                }

                // 親が配列外、または子より後ろに登録されている場合は、
                // 不正な階層として現在ノードのローカル行列だけを使用する。
                if (node.parentIndex >= nodes.size() ||
                    node.parentIndex >= i)
                {
                    m_nodeGlobalMatrices[i] = currentLocal;
                    continue;
                }

                // SimpleMathの行ベクトル方式では、現在ノードのローカル変換の後ろに
                // 親ノードの現在グローバル変換を掛ける。
                m_nodeGlobalMatrices[i] =
                    currentLocal * m_nodeGlobalMatrices[node.parentIndex];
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
