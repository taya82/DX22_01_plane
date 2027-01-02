#pragma once

#include <memory>
#include <my/observer_ptr.h>

#include "Component.h"
#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Core/RenderLayer.h"
#include "Engine/System/Render/RenderState.h"
#include "Engine/System/Scene/Renderable.h"

namespace Graphics
{
    namespace Assets
    {
        class Shader;
        class Material;
        enum class ShaderType;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Core
    {
        enum class Layer;
    }

    namespace Component
    {
        class Transform;

        /// <summary>
        /// <para>描画コンポーネントの基底クラス</para>
        /// <para>描画に必要な機能を定義する</para>
        /// </summary>
        class Renderer : public Component, public System::Scene::Renderable
        {
            TYPE_INFO(Renderer, &Component::s_typeInfo);

        public:
            explicit Renderer(Game::Object::GameObject& owner) :
                Component(owner),
                m_ownerLayer(Core::Layer::DEFAULT),
                System::Scene::Renderable(Component::GetScene())
            {}

            ~Renderer() override = default;

            [[nodiscard]] bool IsRenderEnabled() const override;

            [[nodiscard]] bool IsFrustumCullingEnabled() const override
            {
                return m_frustumCullingEnabled;
            }

            void Draw(const System::Scene::RenderCamera& camera) override = 0;

        public:
            // --- ゲッター ---

            [[nodiscard]] System::Scene::RenderLayer GetRenderLayer() const override
            {
                return Core::ToRenderLayer(m_ownerLayer);
            }

            [[nodiscard]] Common::Math::Bounds GetRenderBounds() const override
            {
                return CalculateWorldBounds();
            }

            // --- セッター ---

            void SetShader(std::shared_ptr<const Graphics::Assets::Shader> shader)
            {
                if (shader)
                {
                    m_shaders.emplace_back(shader);
                }
            }

            void SetMaterials(const std::vector<std::shared_ptr<const Graphics::Assets::Material>>& materials)
            {
                m_materials = materials;
            }

            void SetUVMatrix(const Common::Math::Matrix& uvMatrix)
            {
                m_uvMatrix = uvMatrix;
            }

            void SetFrustumCullingEnabled(bool enabled)
            {
                m_frustumCullingEnabled = enabled;
            }

            void SetRenderSettings(const System::Render::RenderStateSettings& settings)
            {
                m_renderSettings = settings;
            }

        protected:
            // 派生クラスのDraw内でRenderStateScopeに渡して適用する。
            System::Render::RenderStateSettings m_renderSettings;

            // マテリアル情報
            std::vector<std::shared_ptr<const Graphics::Assets::Material>> m_materials;
            // シェーダー情報
            std::vector<std::shared_ptr<const Graphics::Assets::Shader>> m_shaders;

            // UV変換行列
            Common::Math::Matrix m_uvMatrix;

            // Boundsのキャッシュ
            // 派生クラスで計算する
            Common::Math::Bounds m_localBounds;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

            // 所有するゲームオブジェクトのレイヤー
            Core::Layer m_ownerLayer;

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            bool m_frustumCullingEnabled = true;
            [[nodiscard]] Common::Math::Bounds CalculateWorldBounds() const;
        };
    }  // namespace Component
}  // namespace Game
