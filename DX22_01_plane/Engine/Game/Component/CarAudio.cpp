//インクルード=================================================
#include "CarAudio.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/TitleCar.h"
#include "Engine/Game/State/CarDriveTypes.h"
#include "SandDustEmitter.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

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
        /// 走行状態を参照する車両と、発進・着地を判定する砂煙を取得する。
        /// </summary>
        void CarAudio::OnAwake()
        {
            if (!m_owner->GetTypeInfo().is_derived_from(Game::Object::Car::s_typeInfo))
            {
                return;
            }

            m_pCar  = static_cast<const Game::Object::Car*>(m_owner.get());
            m_pDust = m_owner->FindComponent<SandDustEmitter>();
            if (m_owner->GetTypeInfo().is_derived_from(Game::Object::TitleCar::s_typeInfo))
            {
                m_pTitleCar = static_cast<const Game::Object::TitleCar*>(m_owner.get());
            }
        }

        /// <summary>
        /// フェードアウト中の音量は保ち、無効化時に空転音と走行音を止める。
        /// </summary>
        void CarAudio::OnDisable()
        {
            SetWheelspinSound(false);
            m_launchSoundCooldown = 0.0f;
            if (m_drivingSoundsActive)
            {
                MuteDrivingSounds();
            }
        }

        /// <summary>
        /// 砂煙の更新後に走行音を合わせる。タイトルでは操作開始前の着地や遷移中の発進も扱う。
        /// </summary>
        void CarAudio::FixedUpdate()
        {
            if (!m_pCar || !m_drivingSoundsActive)
            {
                return;
            }
            if (!m_pTitleCar && !m_pCar->AreControlsEnabled())
            {
                m_launchSoundCooldown = 0.0f;
                return;
            }
            if (!m_pTitleCar && API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            constexpr float dt  = Utility::Timer::FIXED_DELTA_TIME;
            const bool spinning = m_pTitleCar && m_pTitleCar->IsWheelSpinning();
            UpdateDrivingSounds(dt, spinning);
            UpdateDustSounds(dt);

            if (m_pTitleCar)
            {
                // 離地では空転音だけを止め、グリップが戻るときだけ発進音に切り替える。
                const bool launching = m_pTitleCar->IsLastWheelspinStep();
                SetWheelspinSound(spinning && !launching);
                if (launching)
                {
                    API::Audio().Play("SandLaunchSE");
                }
            }
        }

        /// <summary>
        /// 再配置前の車速と発進音の待ち時間をリセットする。
        /// </summary>
        void CarAudio::OnVehicleReset()
        {
            // 無効化中やフェードアウト中に音量を戻さない。
            ResetDrivingSounds(m_drivingSoundsActive && IsActiveInHierarchy());
        }

        /// <summary>
        /// 待機中からループを開始し、走行中は音量と音程だけを変える。
        /// </summary>
        void CarAudio::StartDrivingSounds()
        {
            ResetDrivingSounds(true);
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
            SetWheelspinSound(false);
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
        /// 走行音の状態を初期化し、必要に応じてアイドリングに戻す。
        /// </summary>
        /// <param name="restoreIdle">アイドリング時の音量と音程を適用するかどうか</param>
        void CarAudio::ResetDrivingSounds(bool restoreIdle)
        {
            m_engineSpeedRatio    = 0.0f;
            m_launchSoundCooldown = 0.0f;
            SetWheelspinSound(false);

            if (!restoreIdle)
            {
                return;
            }

            MuteDrivingSounds();
            API::Audio().SetFrequencyRatio("EngineIdleSE", 1.0f);
            API::Audio().SetFrequencyRatio("EngineDriveSE", 0.62f);
            API::Audio().SetVolume("EngineIdleSE", IDLE_VOLUME);
        }

        /// <summary>
        /// 車速、駆動、接地状態に走行音を合わせる。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <param name="spinning">タイヤが空転中かどうか</param>
        void CarAudio::UpdateDrivingSounds(float deltaTime, bool spinning)
        {
            const auto state       = m_pCar->GetDriveState();
            const bool driving     = state == State::DriveState::Forward || state == State::DriveState::Reverse;
            const bool grounded    = m_pCar->CountGroundedWheels() > 0;
            const float speed      = m_pCar->CalculatePlanarSpeedMps();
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
        }

        /// <summary>
        /// 砂煙の発生に合わせて着地音を鳴らす。通常走行では発進音も砂煙に合わせる。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void CarAudio::UpdateDustSounds(float deltaTime)
        {
            constexpr float LAUNCH_SOUND_INTERVAL = 1.38f;  // SandLaunch.wav の長さ [s]

            m_launchSoundCooldown = (std::max)(0.0f, m_launchSoundCooldown - deltaTime);
            if (!m_pDust || !m_pDust->IsActiveInHierarchy())
            {
                return;
            }
            if (m_pDust->IsLandingBurst())
            {
                API::Audio().Play("LandingSE");
            }
            else if (!m_pTitleCar && m_pDust->IsLaunchBurst() && m_launchSoundCooldown <= 0.0f)
            {
                API::Audio().Play("SandLaunchSE");
                m_launchSoundCooldown = LAUNCH_SOUND_INTERVAL;
            }
        }

        /// <summary>
        /// タイトルの空転中だけ砂を削る音を鳴らし、離地時と発進時に止める。
        /// </summary>
        /// <param name="playing">接地して空転中かどうか</param>
        void CarAudio::SetWheelspinSound(bool playing)
        {
            if (m_wheelspinSoundPlaying == playing)
            {
                return;
            }

            m_wheelspinSoundPlaying = playing;
            if (playing)
            {
                API::Audio().Play("SandSlipSE");
            }
            else
            {
                API::Audio().Stop("SandSlipSE");
            }
        }
    }  // namespace Component
}  // namespace Game
