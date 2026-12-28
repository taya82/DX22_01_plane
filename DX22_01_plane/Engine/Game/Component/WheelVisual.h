#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <limits>
#include <string>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Math/CarSteering.h"

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
        class Wheel;

        /// <summary>
        /// 車輪の見た目を物理状態に合わせるコンポーネント
        /// </summary>
        class WheelVisual : public Component
        {
            TYPE_INFO(WheelVisual, &Component::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = Math::CarSteering::WHEEL_COUNT;
            using WheelArray                         = std::array<my::observer_ptr<Wheel>, WHEEL_COUNT>;
            using NodeNames                          = std::array<std::string, WHEEL_COUNT>;

        public:
            // 車輪とノード名は同じ順序で渡す
            WheelVisual(Game::Object::GameObject& owner,
                        const WheelArray& wheels,
                        float modelScale,
                        const NodeNames& nodeNames,
                        const NodeNames& armNodeNames = NodeNames {});

            void LateUpdate() override;
            void RefreshModelNodes();

            void UpdateVisualSteering(float steeringAngle, float forwardSpeed, float yawRate, bool grounded, float deltaTime);
            void ResetVisualSteering();

        public:
            // --- セッター ---

            void SetSteeringAngles(const std::array<float, WHEEL_COUNT>& angles)
            {
                m_steeringAngles = angles;
            }

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            static constexpr std::size_t INVALID_NODE_INDEX = (std::numeric_limits<std::size_t>::max)();

        private:
            WheelArray m_wheels;    // 車輪の参照
            NodeNames m_nodeNames;  // 車輪のノード名

            std::array<std::size_t, WHEEL_COUNT> m_wheelNodeIndices;                 // MeshRendererのノードインデックス
            std::array<DirectX::SimpleMath::Matrix, WHEEL_COUNT> m_wheelMeshToBody;  // 車輪の変換行列
            float m_visualSteeringAngle = 0.0f;                                      // 描画用の内側前輪の操舵角 [rad]
            std::array<float, WHEEL_COUNT> m_steeringAngles {};                      // 描画用の操舵角 [rad]

            NodeNames m_armNodeNames;  // 各車輪に対応するアームのノード名（省略可能）
            std::array<std::size_t, WHEEL_COUNT> m_armNodeIndices;
            std::array<DirectX::SimpleMath::Matrix, WHEEL_COUNT> m_armMeshToBody;
            std::array<DirectX::SimpleMath::Vector3, WHEEL_COUNT> m_armPivots;
            std::array<float, WHEEL_COUNT> m_armInitialAngles {};

            float m_modelScale;

            my::observer_ptr<MeshRenderer> m_pMeshRenderer;

        private:
            void RefreshWheelNodes();
            void RefreshArmNodes();
            void UpdateArmVisual(std::size_t index, const DirectX::SimpleMath::Vector3& wheelCenter, const DirectX::SimpleMath::Matrix& bodyMatrix);
        };
    }  // namespace Component
}  // namespace Game
