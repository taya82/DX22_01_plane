#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>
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

        private:
            // メッシュ情報
            std::shared_ptr<const Graphics::Assets::MeshAsset> m_pMesh;
            
            // ボーン行列
            std::vector<DirectX::SimpleMath::Matrix> m_boneMatrices;

        private:
            void BeforeDraw();

        public:
            void Initialize() override;

            void Draw() override;

        public:
            // --- セッター ---

            void SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh);

            void SetBoneMatrices(const std::vector<DirectX::SimpleMath::Matrix>& matrices)
            {
                m_boneMatrices = matrices;
            }
        };
    }  // namespace Component
}  // namespace Game
