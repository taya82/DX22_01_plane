#pragma once

#include <SimpleMath.h>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "Engine/Common/Bounds.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Renderer.h"

namespace Graphics
{
    namespace Assets
    {
        class Mesh;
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
            explicit MeshRenderer(Game::Object::GameObject& owner);

            void Draw(const System::Scene::RenderCamera& camera) override;

            [[nodiscard]] bool IsRenderEnabled() const override
            {
                return m_pMesh && Renderer::IsRenderEnabled();
            }

            [[nodiscard]] bool IsCastsShadows() const override
            {
                return m_castShadow;
            }

            [[nodiscard]] std::optional<std::size_t> FindNodeIndex(std::string_view nodeName) const;
            [[nodiscard]] std::vector<std::size_t> FindNodeIndices(std::string_view nodeName) const;

            void ResetNodeLocalMatrices();

        public:
            // --- ゲッター ---

            [[nodiscard]] std::optional<DirectX::SimpleMath::Matrix> GetNodeInitialModelMatrix(std::size_t nodeIndex) const
            {
                return CalculateNodeInitialModelMatrix(nodeIndex);
            }

            [[nodiscard]] std::optional<Common::Bounds> GetNodeLocalBounds(std::size_t nodeIndex) const
            {
                return ReadNodeLocalBounds(nodeIndex);
            }

            [[nodiscard]] DirectX::SimpleMath::Matrix GetShadowProxyMatrix() const override
            {
                return CalculateShadowProxyMatrix();
            }

            // --- セッター ---

            void SetMesh(std::shared_ptr<const Graphics::Assets::Mesh> mesh)
            {
                m_pMesh = std::move(mesh);
                RefreshMeshState();
            }

            void SetNodeLocalMatrix(std::size_t nodeIndex, const DirectX::SimpleMath::Matrix& matrix)
            {
                if (nodeIndex < m_nodeLocalMatrices.size())
                {
                    m_nodeLocalMatrices[nodeIndex] = matrix;
                    m_nodeWorldOverrides[nodeIndex].reset();
                }
            }

            void SetNodeWorldMatrix(std::size_t nodeIndex, const DirectX::SimpleMath::Matrix& world)
            {
                if (nodeIndex < m_nodeWorldOverrides.size())
                {
                    m_nodeWorldOverrides[nodeIndex] = world;
                }
            }

            // nullptr を指定するとメッシュ本来のマテリアルに戻す。
            void SetNodeMaterial(std::size_t nodeIndex, std::shared_ptr<const Graphics::Assets::Material> material)
            {
                if (nodeIndex < m_nodeMaterialOverrides.size())
                {
                    m_nodeMaterialOverrides[nodeIndex] = std::move(material);
                }
            }

            void SetBoneMatrices(const std::vector<DirectX::SimpleMath::Matrix>& matrices)
            {
                m_boneMatrices = matrices;
            }

            void SetCastShadow(bool enabled)
            {
                m_castShadow = enabled;
            }

            void SetReceiveShadow(bool enabled)
            {
                m_receiveShadow = enabled;
            }

        protected:
            void OnAwake() override;

        private:
            bool m_castShadow;
            bool m_receiveShadow;

            // メッシュ情報
            std::shared_ptr<const Graphics::Assets::Mesh> m_pMesh;

            // ノードごとに追加適用するローカル行列
            std::vector<DirectX::SimpleMath::Matrix> m_nodeLocalMatrices;

            // 親子階層を反映したノードごとの現在グローバル行列
            std::vector<DirectX::SimpleMath::Matrix> m_nodeGlobalMatrices;
            std::vector<std::optional<DirectX::SimpleMath::Matrix>> m_nodeWorldOverrides;

            // ノードごとに差し替えるマテリアル
            std::vector<std::shared_ptr<const Graphics::Assets::Material>> m_nodeMaterialOverrides;

            // ボーン行列
            std::vector<DirectX::SimpleMath::Matrix> m_boneMatrices;

        private:
            void BeforeDraw();

            // ノードの初期ローカル行列と追加ローカル行列から現在グローバル行列を更新する
            void UpdateNodeMatrices();

            [[nodiscard]] std::optional<DirectX::SimpleMath::Matrix> CalculateNodeInitialModelMatrix(std::size_t nodeIndex) const;
            [[nodiscard]] std::optional<Common::Bounds> ReadNodeLocalBounds(std::size_t nodeIndex) const;

            [[nodiscard]] DirectX::SimpleMath::Matrix CalculateShadowProxyMatrix() const;

            // 指定したワールド行列を定数バッファへ書き込む
            void WriteWorldBuffer(const DirectX::SimpleMath::Matrix& world) const;

            void RefreshMeshState();
        };
    }  // namespace Component
}  // namespace Game
