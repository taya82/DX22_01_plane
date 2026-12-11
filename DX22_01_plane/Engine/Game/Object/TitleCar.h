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

            [[nodiscard]] bool IsWheelSpinning() const override;

        public:
            // --- ゲッター ---

            [[nodiscard]] float GetWheelspinProgress() const;

            [[nodiscard]] bool HasLaunched() const;

            [[nodiscard]] State::CarDriveState::State GetDriveState() const override;

            // --- セッター ---

            void SetAutoForward(bool enabled);

        private:
            my::observer_ptr<Component::Rigidbody> m_pBody;
            bool m_autoForward         = false;
            float m_groundedLaunchTime = 0.0f;

        private:
            void UpdatePositionConstraints();
        };
    }  // namespace Object
}  // namespace Game
