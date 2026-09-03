#pragma once

#include <SimpleMath.h>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "Renderer.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class MeshAsset;
    }
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// <para>メッシュを描画するコンポーネント</para>
        /// </summary>
        class MeshRenderer : public Renderer
        {
            TYPE_INFO(MeshRenderer, &Renderer::s_typeInfo);

        public:
            void Initialize() override;

            void Draw() override;

            [[nodiscard]] std::optional<std::size_t> FindNodeIndex(std::string_view nodeName) const;
            [[nodiscard]] std::vector<std::size_t> FindNodeIndices(std::string_view nodeName) const;

            void ResetNodeLocalMatrices();

        public:
            // --- セッター ---

            void SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh)
            {
                m_pMesh = std::move(mesh);
                RefreshMeshState();
            }

            void SetNodeLocalMatrix(std::size_t nodeIndex, const DirectX::SimpleMath::Matrix& matrix)
            {
                if (nodeIndex < m_nodeLocalMatrices.size())
                {
                    m_nodeLocalMatrices[nodeIndex] = matrix;
                }
            }

            void SetBoneMatrices(const std::vector<DirectX::SimpleMath::Matrix>& matrices)
            {
                m_boneMatrices = matrices;
            }

        private:
            // メッシュ情報
            std::shared_ptr<const Graphics::Assets::MeshAsset> m_pMesh;

            // ノードごとに追加適用するローカル行列
            std::vector<DirectX::SimpleMath::Matrix> m_nodeLocalMatrices;

            // 親子階層を反映したノードごとの現在グローバル行列
            std::vector<DirectX::SimpleMath::Matrix> m_nodeGlobalMatrices;

            // ボーン行列
            std::vector<DirectX::SimpleMath::Matrix> m_boneMatrices;

        private:
            void BeforeDraw();

            // ノードの初期ローカル行列と追加ローカル行列から現在グローバル行列を更新する
            void UpdateNodeMatrices();

            // 指定したワールド行列を定数バッファへ書き込む
            void WriteWorldBuffer(const DirectX::SimpleMath::Matrix& world) const;

            void RefreshMeshState();
        };
    }  // namespace Component
}  // namespace Game
