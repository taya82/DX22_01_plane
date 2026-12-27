#pragma once

#include "Car.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
    }

    namespace Object
    {
        /// <summary>
        /// タイトル画面などに配置する、操作入力を受け付けない車。
        /// サスペンションや車輪を含む物理挙動はCarから継承する。
        /// </summary>
        class TitleCar : public Car
        {
            TYPE_INFO(TitleCar, &Car::s_typeInfo);

        public:
            using Car::Car;

            void OnAwake() override;

            void FixedUpdate() override;

            void StartDriveIn(const DirectX::SimpleMath::Vector3& stopPosition);

            [[nodiscard]] bool IsDrivingIn() const
            {
                return m_driveInTimeLeft > 0.0f;
            }

            [[nodiscard]] bool IsWheelSpinning() const override;

            [[nodiscard]] bool HasLaunched() const;

        public:
            // --- ゲッター ---

            [[nodiscard]] float GetWheelspinProgress() const;


            [[nodiscard]] State::CarDriveState::State GetDriveState() const override;

            // --- セッター ---

            void SetAutoForward(bool enabled);

        protected:
            void OnDisable() override;

        private:
            my::observer_ptr<Component::Rigidbody> m_pBody;
            DirectX::SimpleMath::Vector3 m_stopPosition;
            float m_driveInTimeLeft      = 0.0f;
            bool m_autoForward           = false;
            float m_groundedLaunchTime   = 0.0f;
            bool m_wheelspinSoundPlaying = false;

        private:
            void SetWheelspinSound(bool playing);
            void UpdateDriveIn(float deltaTime);
            void UpdatePositionConstraints();
        };
    }  // namespace Object
}  // namespace Game
