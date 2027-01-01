#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <my/observer_ptr.h>
#include <optional>

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Math/CarSteering.h"

namespace Game
{
    namespace Object
    {
        class Car;
        class TitleCar;
    }  // namespace Object

    namespace Component
    {
        class Rigidbody;
        class SandDustRenderer;

        /// <summary>
        /// 車輪の接地と車速に応じて、走行・発進・着地時の砂埃を発生させる。
        /// </summary>
        class SandDustEmitter : public CarComponent
        {
            TYPE_INFO(SandDustEmitter, &CarComponent::s_typeInfo);

        public:
            SandDustEmitter(Game::Object::GameObject& owner, my::observer_ptr<SandDustRenderer> renderer);

            void FixedUpdate() override;
            void OnVehicleReset() override;

            // 空中配置の落下演出では、離地を待たずに最初の滞空時間を測る。
            void BeginInitialFall()
            {
                m_airborneTime = 0.0f;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] bool IsLaunchBurst() const
            {
                return m_launchBurst;
            }

            [[nodiscard]] bool IsLandingBurst() const
            {
                return m_landingBurst;
            }

        public:
            // --- セッター ---

            void SetOwnerCar(my::observer_ptr<Game::Object::Car> car);
            void SetGroundBody(my::observer_ptr<Rigidbody> groundBody);

        protected:
            void OnDisable() override;

        private:
            static constexpr float DUST_START_SPEED  = 1.0f;           // 砂埃が舞い始める車速 [m/s]
            static constexpr float DUST_FULL_SPEED   = 240.0f / 3.6f;  // 速度計の上限で発生量と粒径が最大になる [m/s]
            static constexpr float DUST_MAX_RATE     = 48.0f;          // 1輪あたりの最大発生数 [個/s]
            static constexpr std::size_t WHEEL_COUNT = Math::CarSteering::WHEEL_COUNT;

        private:
            /// <summary>
            /// 車輪ごとの砂埃発生情報を保持する
            /// </summary>
            struct WheelEmission
            {
                std::optional<DirectX::SimpleMath::Vector3> previous;  // 直前の接地中心
                float remainder = 0.0f;                                // 次の固定更新へ繰り越す発生量
            };

        private:
            my::observer_ptr<Game::Object::Car> m_pCar;
            my::observer_ptr<const Game::Object::TitleCar> m_pTitleCar;
            my::observer_ptr<Rigidbody> m_pGroundBody;
            my::observer_ptr<SandDustRenderer> m_pRenderer;
            std::array<WheelEmission, WHEEL_COUNT> m_wheels;
            std::optional<float> m_airborneTime;   // 計測中の滞空時間 [s]。未設定なら離地待ち。
            std::optional<float> m_previousSpeed;  // 直前の接地ステップの車速 [m/s]
            float m_launchAcceleration = 0.0f;     // 路面の細かな振動を除いた加速度 [m/s²]
            float m_launchTimeLeft     = 0.0f;     // 発進砂煙を追加する残り時間 [s]
            bool m_launchArmed         = true;     // 次の急加速で噴き上げられるか
            bool m_launchBurst         = false;    // 今回の固定更新で発進砂煙を噴き上げたか
            bool m_landingBurst        = false;    // 今回の固定更新で着地したか

        private:
            void EmitFromWheels();
            void EmitLaunchDust(const DirectX::SimpleMath::Vector3& position,
                                const DirectX::SimpleMath::Vector3& normal,
                                const DirectX::SimpleMath::Vector3& driveDirection,
                                int count);
            void EmitLandingDust(const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Vector3& normal, float airborneTime);
            void Emit(const DirectX::SimpleMath::Vector3& position,
                      const DirectX::SimpleMath::Vector3& normal,
                      const DirectX::SimpleMath::Vector3& motion,
                      float strength);

            void ResetWheelHistory();
            void ResetLaunchDust();
            int UpdateLaunchDustCount(float speed, bool isDriving, bool isWheelSpinning);
        };
    }  // namespace Component
}  // namespace Game
