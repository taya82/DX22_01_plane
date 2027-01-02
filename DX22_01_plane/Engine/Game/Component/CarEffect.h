#pragma once

#include <array>
#include <cstddef>
#include <my/observer_ptr.h>
#include <optional>

#include "CarComponent.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/CarParticleEffects.h"
#include "Engine/Game/Data/WheelIndex.h"
#include "ParticleEmitter.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;

        /// <summary>
        /// 車輪の接地と車速に応じて、走行・発進・着地時の砂埃を発生させる。
        /// </summary>
        class CarEffect : public CarComponent
        {
            TYPE_INFO(CarEffect, &CarComponent::s_typeInfo);

        public:
            CarEffect(Game::Object::GameObject& owner, my::observer_ptr<ParticleEmitter> emitter);

            void FixedUpdate() override;
            void OnVehicleReset() override;

            // 空中配置の落下演出では、離地を待たずに最初の滞空時間を測る。
            void BeginInitialFall()
            {
                m_airborneTime = 0.0f;
            }

        public:
            // --- ゲッター ---

            /// <summary>
            /// 車両に適用しているエフェクトを取得する。
            /// </summary>
            /// <returns>走行・急発進・着地に使うエフェクト一式への参照</returns>
            [[nodiscard]] const Data::CarParticleEffects& GetEffects() const
            {
                return m_effects;
            }

            /// <summary>
            /// 急発進による砂煙の噴き上げを検出する。
            /// </summary>
            /// <returns>今回の固定更新で噴き上げを開始した場合はtrue</returns>
            [[nodiscard]] bool IsLaunchBurst() const
            {
                return m_launchBurst;
            }

            /// <summary>
            /// 滞空後の最初の接地を検出する。
            /// </summary>
            /// <returns>今回の固定更新で着地時の砂煙の発生条件を満たした場合はtrue</returns>
            [[nodiscard]] bool IsLandingBurst() const
            {
                return m_landingBurst;
            }

        public:
            // --- セッター ---

            void SetGroundBody(my::observer_ptr<Rigidbody> groundBody);
            void SetEffects(const Data::CarParticleEffects& effects);

        protected:
            void OnDisable() override;

        private:
            static constexpr float DUST_START_SPEED  = 1.0f;           // 砂埃が舞い始める車速 [m/s]
            static constexpr float DUST_FULL_SPEED   = 240.0f / 3.6f;  // 速度計の上限で発生量と粒径が最大になる [m/s]
            static constexpr std::size_t WHEEL_COUNT = Data::WheelIndex::COUNT;

        private:
            /// <summary>
            /// 車輪ごとの砂埃発生情報を保持する
            /// </summary>
            struct WheelEmission
            {
                std::optional<Common::Math::Vector3> previous;  // 直前の接地中心
                float remainder = 0.0f;                         // 次の固定更新へ繰り越す発生量
            };

        private:
            my::observer_ptr<Rigidbody> m_pGroundBody;
            const my::observer_ptr<ParticleEmitter> m_pEmitter;
            Data::CarParticleEffects m_effects;
            ParticleEmitter::Playback m_launchPlayback;
            std::array<WheelEmission, WHEEL_COUNT> m_wheels;
            std::optional<float> m_airborneTime;   // 計測中の滞空時間 [s]。未設定なら離地待ち。
            std::optional<float> m_previousSpeed;  // 直前の接地ステップの車速 [m/s]
            float m_launchAcceleration = 0.0f;     // 路面の細かな振動を除いた加速度 [m/s²]
            bool m_launchArmed         = true;     // 次の急加速で噴き上げられるか
            bool m_launchBurst         = false;    // 今回の固定更新で発進砂煙を噴き上げたか
            bool m_landingBurst        = false;    // 今回の固定更新で着地したか

        private:
            void EmitFromWheels();
            void ResetWheelHistory();
            void ResetLaunchDust();
            int UpdateLaunchDustCount(float speed, bool isDriving, bool isWheelSpinning);
        };
    }  // namespace Component
}  // namespace Game
