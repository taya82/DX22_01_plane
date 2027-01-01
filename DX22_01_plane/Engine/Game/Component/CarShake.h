#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>
#include <optional>

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class Car;
    }  // namespace Object

    namespace Component
    {
        class Rigidbody;

        /// <summary>
        /// 車体の動きと車輪の接地状態から、走行演出に使う揺れを求める。
        /// </summary>
        class CarShake : public CarComponent
        {
            TYPE_INFO(CarShake, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            void FixedUpdate() override;
            void Update() override;
            void OnVehicleReset() override;

            void ResetShake();

            [[nodiscard]] DirectX::SimpleMath::Vector2 CalculateImpactShake() const;

        public:
            // --- ゲッター ---

            // 各変位は右・上を正とし、最大振幅を1とする。表示先で実際の移動量に換算する。
            [[nodiscard]] const DirectX::SimpleMath::Vector2& GetLaunchShake() const
            {
                return m_launchShake.offset;
            }

            [[nodiscard]] const DirectX::SimpleMath::Vector2& GetSway() const
            {
                return m_sway.offset;
            }

        protected:
            void OnAwake() override;
            void OnDisable() override;

        private:
            /// <summary>
            /// 直近の物理ステップでの車体の動きをまとめた構造体
            /// </summary>
            struct Motion
            {
                DirectX::SimpleMath::Vector3 velocityChange;  // 車体基準の速度変化（右・上・前が正）[m/s]
                float previousPlanarSpeed;                    // 変化前の平面速度 [m/s]
            };

            /// <summary>
            /// 発進・再加速時の揺れの状態を保持する構造体
            /// </summary>
            struct LaunchShake
            {
                DirectX::SimpleMath::Vector2 offset;
                float groundSpeed      = 0.0f;  // 平滑化した水平速度 [m/s]
                float acceleration     = 0.0f;  // 水平速度の変化率 [m/s²]
                float elapsed          = 0.0f;  // 揺れ始めてからの経過時間 [秒]
                float strength         = 0.0f;  // 揺れの強さ（0～1）
                bool wasDrivingForward = false;
                bool initialized       = false;
            };

            /// <summary>
            /// 旋回・起伏による変位と衝突直後の衝撃の状態を保持する構造体
            /// </summary>
            struct Sway
            {
                DirectX::SimpleMath::Vector2 acceleration;  // 平滑化した左右・上下加速度 [m/s²]
                DirectX::SimpleMath::Vector2 offset;
                DirectX::SimpleMath::Vector2 impact;
                float impactRemaining = 0.0f;  // 余震の残り時間 [秒]
            };

        private:
            my::observer_ptr<const Game::Object::Car> m_pCar;
            my::observer_ptr<Rigidbody> m_pRigidbody;

            // 生成・復帰直後は、連続した2回の速度が揃うまで速度差を使わない。
            std::optional<DirectX::SimpleMath::Vector3> m_previousVelocity;
            std::optional<Motion> m_motion;
            LaunchShake m_launchShake;
            Sway m_sway;

        private:
            [[nodiscard]] bool CanUpdate() const;
            void ResetOffsets();
            void UpdateMotion();
            void UpdateLaunchShake(float dt);
        };
    }  // namespace Component
}  // namespace Game
