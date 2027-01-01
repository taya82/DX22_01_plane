#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <limits>
#include <my/observer_ptr.h>

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Math/CarSteering.h"

namespace Game
{
    namespace Object
    {
        class Car;
    }  // namespace Object

    namespace Component
    {
        class MeshRenderer;
        class Rigidbody;

        /// <summary>
        /// 車輪の見た目を物理状態に合わせるコンポーネント
        /// </summary>
        class WheelVisual : public CarComponent
        {
            TYPE_INFO(WheelVisual, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            void FixedUpdate() override;
            void LateUpdate() override;
            void OnVehicleReset() override;
            void OnVehicleModelChanged() override;

            void ResetVisualSteering();

        protected:
            void OnAwake() override;
            void OnDisable() override;
            void OnDestroy() override;

        private:
            static constexpr std::size_t WHEEL_COUNT        = Math::CarSteering::WHEEL_COUNT;
            static constexpr std::size_t INVALID_NODE_INDEX = (std::numeric_limits<std::size_t>::max)();

        private:
            my::observer_ptr<const Game::Object::Car> m_pCar;
            my::observer_ptr<Rigidbody> m_pRigidbody;
            my::observer_ptr<MeshRenderer> m_pMeshRenderer;

            std::array<std::size_t, WHEEL_COUNT> m_wheelNodeIndices;                 // MeshRendererのノードインデックス
            std::array<DirectX::SimpleMath::Matrix, WHEEL_COUNT> m_wheelMeshToBody;  // 車輪の変換行列
            float m_visualSteeringAngle = 0.0f;                                      // 描画用の内側前輪の操舵角 [rad]

            std::array<std::size_t, WHEEL_COUNT> m_armNodeIndices;
            std::array<DirectX::SimpleMath::Matrix, WHEEL_COUNT> m_armMeshToBody;
            std::array<DirectX::SimpleMath::Vector3, WHEEL_COUNT> m_armPivots;
            std::array<float, WHEEL_COUNT> m_armInitialAngles {};

        private:
            void UpdateVisualSteering(float deltaTime);
            void RefreshWheelNodes(const DirectX::SimpleMath::Matrix& scale);
            void RefreshArmNodes(const DirectX::SimpleMath::Matrix& scale);
            void UpdateArmVisual(std::size_t index, const DirectX::SimpleMath::Vector3& wheelCenter, const DirectX::SimpleMath::Matrix& bodyMatrix);
        };
    }  // namespace Component
}  // namespace Game
