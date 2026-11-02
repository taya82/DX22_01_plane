#pragma once

#include <DirectXCollision.h>
#include <SimpleMath.h>
#include <bitset>
#include <initializer_list>
#include <my/observer_ptr.h>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/core/Layer.h"
#include "engine/system/scene/RenderCamera.h"

namespace Game
{
    namespace Component
    {
        class Transform;

        /// <summary>
        /// カメラの基底クラス
        /// </summary>
        class Camera : public Component, public System::Scene::RenderCamera
        {
            TYPE_INFO(Camera, &Component::s_typeInfo);

        public:
            Camera(Game::Object::GameObject& owner);
            ~Camera() override = default;

            [[nodiscard]] bool IsRenderEnabled() const override;
            [[nodiscard]] bool IsTargetsRenderLayer(System::Scene::RenderLayerId layer) const override;

            // 所属レイヤーとは独立した描画対象。空の指定は何も描画しない。
            void RegisterTargetLayers(std::initializer_list<Core::Layer> layers);
            [[nodiscard]] bool IsTargetsLayer(Core::Layer layer) const;

            // シーンではなく、Game側のカメラ操作から呼ぶ切り替え処理。
            static bool Switch(my::observer_ptr<Camera> currentCamera, my::observer_ptr<Camera> nextCamera);

            void Adapt() override                                                            = 0;
            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override = 0;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetLookAt() const -> const DirectX::SimpleMath::Vector3&
            {
                return m_lookAt;
            }

            [[nodiscard]] DirectX::SimpleMath::Vector3 GetShadowFocus() const override
            {
                return CalculateShadowFocus();
            }

            // --- セッター ---

            void SetLookAt(const DirectX::SimpleMath::Vector3& position)
            {
                m_lookAt = position;
            }

        protected:
            DirectX::SimpleMath::Vector3 m_lookAt;

            // 行列
            DirectX::SimpleMath::Matrix m_viewMatrix;
            DirectX::SimpleMath::Matrix m_projectionMatrix;

            // トランスフォーム
            my::observer_ptr<Game::Component::Transform> m_pTransform;

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            std::bitset<static_cast<size_t>(Core::Layer::LAYER_MAX)> m_targetLayers;

        private:
            [[nodiscard]] DirectX::SimpleMath::Vector3 CalculateShadowFocus() const;
        };
    }  // namespace Component
}  // namespace Game
