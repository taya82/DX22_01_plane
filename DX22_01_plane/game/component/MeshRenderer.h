#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <vector>

#include "Renderer.h"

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
        private:
            // メッシュ情報
            std::shared_ptr<const Graphics::Assets::MeshAsset> m_pMesh;
            
            // ボーン行列
            std::vector<DirectX::SimpleMath::Matrix> m_boneMatrices;

        private:
            void BeforeDraw();

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Renderer::s_typeInfo};

        public:
            void Initialize() override;

            void Draw() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return MeshRenderer::s_typeInfo;
            }

            // --- セッター ---

            void SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh);

            void SetBoneMatrices(const std::vector<DirectX::SimpleMath::Matrix>& matrices)
            {
                m_boneMatrices = matrices;
            }
        };
    }  // namespace Component
}  // namespace Game
