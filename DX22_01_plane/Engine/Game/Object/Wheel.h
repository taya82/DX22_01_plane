#pragma once

#include <SimpleMath.h>

#include "GameObject.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class WheelCollider;
    }  // namespace Component

    namespace Object
    {
        /// <summary>
        /// 車輪を表すゲームオブジェクト
        /// </summary>
        class Wheel : public GameObject
        {
            TYPE_INFO(Wheel, &GameObject::s_typeInfo);

        public:
            explicit Wheel(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Initialize() override;
            void Finalize() override;

            // 駆動力を車軸トルクへ変換する
            void ApplyDriveForce(float force, float maxSpeed);

            // 車体に対する車輪の回転を減速する。制動だけで逆回転させない。
            void ApplyBrakeForce(float force, float deltaTime, const DirectX::SimpleMath::Vector3& bodyAngularVelocity);

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetRigidbody() const -> my::observer_ptr<Component::Rigidbody>
            {
                return m_pRigidbody;
            }

            [[nodiscard]] auto GetCollider() const -> my::observer_ptr<Component::WheelCollider>
            {
                return m_pCollider;
            }

        private:
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            my::observer_ptr<Component::WheelCollider> m_pCollider;
        };
    }  // namespace Object
}  // namespace Game
