//インクルード=================================================
#include "CarAudio.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "Engine/Game/Object/Car.h"
#include "SandDustRenderer.h"

// API
#include "Engine/API/AudioManagerAPI.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr std::array<const char*, 4> DRIVING_LOOPS = {"EngineIdleSE", "EngineDriveSE", "SandRollSE", "WindSpeedSE"};

            constexpr float IDLE_VOLUME      = 0.40f;
            constexpr float DRIVE_VOLUME     = 0.44f;
            constexpr float SAND_ROLL_VOLUME = 0.19f;
            constexpr float WIND_MAX_VOLUME  = 0.28f;
            constexpr float WIND_START_SPEED = 60.0f / 3.6f;   // 風切りが聞こえ始める車速 [m/s]
            constexpr float FULL_SOUND_SPEED = 240.0f / 3.6f;  // 速度計の上限 [m/s]
        }  // namespace

        /// <summary>
        /// 待機中からループを開始し、走行中は音量と音程だけを変える。
        /// </summary>
        void CarAudio::StartDrivingSounds()
        {
            ResetDrivingSounds();
            for (const auto* key : DRIVING_LOOPS)
            {
                API::Audio().Play(key);
            }
            m_drivingSoundsActive = true;
        }

        /// <summary>
        /// ゴールやシーン遷移のフェードを車速による音量更新で上書きしない。
        /// </summary>
        /// <param name="seconds">フェード時間 [秒]</param>
        void CarAudio::FadeOutDrivingSounds(float seconds)
        {
            m_drivingSoundsActive = false;
            for (const auto* key : DRIVING_LOOPS)
            {
                API::Audio().FadeOut(key, seconds);
            }
        }

        /// <summary>
        /// ポーズ中もループの再生位置を保ち、発進と着地の余韻は止める。
        /// </summary>
        void CarAudio::MuteDrivingSounds()
        {
            for (const auto* key : DRIVING_LOOPS)
            {
                API::Audio().SetVolume(key, 0.0f);
            }
            API::Audio().Stop("SandLaunchSE");
            API::Audio().Stop("LandingSE");
        }

        /// <summary>
        /// 再配置時に前の車速や空転を持ち越さず、アイドリングに戻す。
        /// </summary>
        void CarAudio::ResetDrivingSounds()
        {
            m_engineSpeedRatio = 0.0f;
            ResetLaunchSoundCooldown();
            MuteDrivingSounds();
            API::Audio().SetFrequencyRatio("EngineIdleSE", 1.0f);
            API::Audio().SetFrequencyRatio("EngineDriveSE", 0.62f);
            API::Audio().SetVolume("EngineIdleSE", IDLE_VOLUME);
        }

        /// <summary>
        /// 車速、駆動、接地状態と砂煙に走行音を合わせる。
        /// </summary>
        /// <param name="car">走行状態を参照する車両</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <param name="useLaunchDust">砂煙の発生に発進音を合わせるか。タイトルでは空転終了に合わせる。</param>
        void CarAudio::UpdateDrivingSounds(const Game::Object::Car& car, float deltaTime, bool useLaunchDust)
        {
            if (!m_drivingSoundsActive)
            {
                return;
            }

            using DriveState       = State::CarDriveState::State;
            const auto state       = car.GetDriveState();
            const bool driving     = state == DriveState::Forward || state == DriveState::Reverse;
            const bool spinning    = car.IsWheelSpinning();
            const bool grounded    = car.CountGroundedWheels() > 0;
            const float speed      = car.CalculatePlanarSpeedMps();
            const float speedRatio = std::clamp(speed / FULL_SOUND_SPEED, 0.0f, 1.0f);

            // 駆動中は低速から回転を上げ、空転やジャンプでは車速が伸びなくても吹け上がる。
            constexpr float ENGINE_RESPONSE = 0.16f;
            float target                    = driving ? 0.24f + 0.76f * speedRatio : 0.56f * speedRatio;
            if (spinning || (driving && !grounded))
            {
                target = (std::max)(target, spinning ? 0.55f : 0.94f);
            }
            m_engineSpeedRatio = std::lerp(m_engineSpeedRatio, target, deltaTime / (ENGINE_RESPONSE + deltaTime));

            auto& audio = API::Audio();
            audio.SetFrequencyRatio("EngineIdleSE", std::lerp(1.0f, 1.92f, m_engineSpeedRatio));
            audio.SetFrequencyRatio("EngineDriveSE", std::lerp(0.62f, 1.25f, m_engineSpeedRatio));
            audio.SetVolume("EngineIdleSE", IDLE_VOLUME * (1.0f - m_engineSpeedRatio));
            audio.SetVolume("EngineDriveSE", DRIVE_VOLUME * m_engineSpeedRatio);

            // タイヤの音だけを離地中に消し、風切りはジャンプ中も車速に追従させる。
            const float ratio = std::clamp((speed - WIND_START_SPEED) / (FULL_SOUND_SPEED - WIND_START_SPEED), 0.0f, 1.0f);
            audio.SetVolume("WindSpeedSE", WIND_MAX_VOLUME * ratio);
            audio.SetVolume("SandRollSE", grounded ? SAND_ROLL_VOLUME * std::sqrt(speedRatio) : 0.0f);

            // 砂煙の最初の固定更新だけを使い、4輪の着地を車体1台分として鳴らす。
            constexpr float LAUNCH_SOUND_INTERVAL = 1.38f;  // SandLaunch.wav の長さ [s]

            m_launchSoundCooldown = (std::max)(0.0f, m_launchSoundCooldown - deltaTime);
            const auto dust       = car.FindComponent<SandDustRenderer>();
            if (!dust || !dust->IsActiveInHierarchy())
            {
                return;
            }
            if (dust->IsLandingBurst())
            {
                audio.Play("LandingSE");
            }
            else if (useLaunchDust && dust->IsLaunchBurst() && m_launchSoundCooldown <= 0.0f)
            {
                audio.Play("SandLaunchSE");
                m_launchSoundCooldown = LAUNCH_SOUND_INTERVAL;
            }
        }
    }  // namespace Component
}  // namespace Game
