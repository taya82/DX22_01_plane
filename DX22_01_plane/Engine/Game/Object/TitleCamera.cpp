//インクルード=================================================
#include "TitleCamera.h"

#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Math/CameraShake.h"
#include "Engine/Game/Object/TitleCar.h"

// API
#include "Engine/API/TimerAPI.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float CAMERA_RIGHT   = 3.0f;   // 車の右側への距離
            constexpr float CAMERA_FRONT   = 8.0f;   // 車の前方への距離（小さいほど車が大きく映る）
            constexpr float CAMERA_HEIGHT  = 3.0f;   // 地面からのカメラの高さ。低めにして迫力を出す
            constexpr float LOOK_AT_HEIGHT = 3.0f;   // 注視点を高めにして車を下へ、空を広く映す
            constexpr float LOOK_AT_RIGHT  = 4.0f;   // 注視点を画面右へずらし、車を画面左に配置する
            constexpr float FOV            = 55.0f;  // 視野角

            constexpr float LANDING_DEPTH       = 0.72f;  // 接地時の沈み込み量 [m]
            constexpr float LANDING_DROP_TIME   = 0.06f;  // 最も低い位置に達するまでの時間 [秒]
            constexpr float LANDING_RETURN_TIME = 0.60f;  // 跳ね返りから余震が収まるまでの時間 [秒]
            constexpr float LANDING_SHAKE_COUNT = 2.0f;   // 沈み切った後に上下する回数
            constexpr float WHEELSPIN_FOV       = 50.0f;  // 空転の終わりまでに絞る視野角 [度]
            constexpr float WHEELSPIN_SHAKE     = 0.10f;  // 空転時の上下の最大振幅 [m]
            constexpr float LAUNCH_SHAKE_DEPTH  = 0.26f;  // グリップが戻った瞬間の沈み込みの強さ [m]
            constexpr float LAUNCH_SHAKE_TIME   = 0.32f;  // 発進後に揺れが収まるまでの時間 [秒]
            constexpr float LAUNCH_FOV          = 65.0f;  // 発進時に広げる視野角 [度]
            constexpr float LAUNCH_FOV_TIME     = 0.50f;  // グリップが戻ってから視野角を広げる時間 [秒]
            constexpr float LAUNCH_PAN_DELAY    = 0.10f;  // グリップが戻ってから振り向くまでの時間 [秒]
            constexpr float LAUNCH_PAN_TIME     = 0.70f;  // 発進方向へ振り向く時間 [秒]
            constexpr float LAUNCH_PAN_DEGREES  = 18.0f;  // 車が画面を抜けるまでに振り向く角度 [度]

            /// <summary>
            /// 演出の始点と終点で動きを緩める。
            /// </summary>
            /// <param name="progress">線形な進行度</param>
            /// <returns>補間後の進行度（0～1）</returns>
            float EaseInOut(float progress)
            {
                const float t = std::clamp(progress, 0.0f, 1.0f);
                return t * t * (3.0f - 2.0f * t);
            }

            /// <summary>
            /// 着地で沈み込んだ後、跳ね返るたびに振幅を小さくして元の高さに戻す。
            /// </summary>
            /// <param name="elapsed">最初の接地からの経過時間 [秒]</param>
            /// <returns>元の高さからの変位 [m]</returns>
            float GetLandingOffset(float elapsed)
            {
                if (elapsed < LANDING_DROP_TIME)
                {
                    return -LANDING_DEPTH * EaseInOut(elapsed / LANDING_DROP_TIME);
                }

                const float progress  = std::clamp((elapsed - LANDING_DROP_TIME) / LANDING_RETURN_TIME, 0.0f, 1.0f);
                const float remaining = 1.0f - progress;
                const float phase     = DirectX::XM_2PI * LANDING_SHAKE_COUNT * progress;
                return -LANDING_DEPTH * remaining * remaining * std::cos(phase);
            }
        }  // namespace

        /// <summary>
        /// レイヤーを設定
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        TitleCamera::TitleCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// カメラコンポーネントの追加
        /// </summary>
        void TitleCamera::OnAwake()
        {
            GameObject::OnAwake();

            m_pCamera = AddComponent<Component::PerspectiveCamera>();
            m_pCamera->RegisterTargetLayers({Core::Layer::DEFAULT, Core::Layer::BACKGROUND, Core::Layer::WORLD_OBJECT, Core::Layer::WORLD_EFFECT});
            m_pCamera->SetVerticalFovDegrees(FOV);

            m_pTransform->SetPosition(0.0f, 20.0f, -10.0f);

            UpdateLookDirection();
        }

        /// <summary>
        /// 車の登場位置にかかわらず、着地点の右前方からタイトルの構図を決める。
        /// </summary>
        /// <param name="target">演出の対象車</param>
        /// <param name="landingPosition">タイトルでの着地点</param>
        /// <param name="playLanding">最初の接地でカメラを揺らすかどうか</param>
        void TitleCamera::SetTarget(my::observer_ptr<TitleCar> target, const Common::Math::Vector3& landingPosition, bool playLanding)
        {
            m_targetCar         = target;
            m_landingTime       = playLanding ? 0.0f : LANDING_DROP_TIME + LANDING_RETURN_TIME;
            m_launchTime        = 0.0f;
            m_launchShakeTime   = 0.0f;
            m_launchShakeOffset = Common::Math::Vector3::Zero;
            if (!m_targetCar)
            {
                return;
            }

            const float direction = DirectX::XMConvertToRadians(m_targetCar->GetTransform()->GetRotation().y);
            const Common::Math::Vector3 carForward(std::sin(direction), 0.0f, std::cos(direction));
            const Common::Math::Vector3 carRight(std::cos(direction), 0.0f, -std::sin(direction));
            const auto cameraPosition =
                landingPosition + carRight * CAMERA_RIGHT + carForward * CAMERA_FRONT + Common::Math::Vector3::UnitY * CAMERA_HEIGHT;
            // 車へ向く視線に対する画面右方向。車自身の右方向とは異なる。
            auto horizontalView = landingPosition - cameraPosition;
            horizontalView.y    = 0.0f;
            horizontalView.Normalize();
            const Common::Math::Vector3 screenRight(horizontalView.z, 0.0f, -horizontalView.x);
            const auto lookAt = landingPosition + Common::Math::Vector3::UnitY * LOOK_AT_HEIGHT + screenRight * LOOK_AT_RIGHT;
            m_pTransform->SetPosition(cameraPosition);

            // 発進時の振り向きに使う初期角度を求める。
            const auto viewDirection = lookAt - cameraPosition;
            m_yaw                    = std::atan2(viewDirection.x, viewDirection.z);
            m_pitch                  = std::atan2(viewDirection.y, std::sqrt(viewDirection.x * viewDirection.x + viewDirection.z * viewDirection.z));
            m_pCamera->SetLookAt(lookAt);
        }

        /// <summary>
        /// 車の着地と発進に合わせてカメラを動かす。
        /// </summary>
        void TitleCamera::Update()
        {
            const float deltaTime = API::Timer().GetDeltaTime();
            if (m_targetCar)
            {
                UpdateLanding(deltaTime);
                UpdateLaunch(deltaTime);
                UpdateLaunchShake(deltaTime);
            }

            GameObject::Update();
        }

        /// <summary>
        /// 最初の接地でカメラと注視点を一緒に沈め、構図の角度を保ったまま元の高さへ戻す。
        /// </summary>
        /// <param name="deltaTime">前回の更新からの経過時間 [秒]</param>
        void TitleCamera::UpdateLanding(float deltaTime)
        {
            constexpr float duration = LANDING_DROP_TIME + LANDING_RETURN_TIME;
            if (m_landingTime >= duration || (m_landingTime == 0.0f && m_targetCar->CountGroundedWheels() == 0))
            {
                return;
            }

            const float previousOffset = GetLandingOffset(m_landingTime);
            m_landingTime              = (std::min)(m_landingTime + deltaTime, duration);
            const auto move            = Common::Math::Vector3::UnitY * (GetLandingOffset(m_landingTime) - previousOffset);
            m_pTransform->Translate(move);
            m_pCamera->SetLookAt(m_pCamera->GetLookAt() + move);
        }

        /// <summary>
        /// 空転中は視野角を絞り、グリップが戻ると同時に視野角を広げて一拍遅れて振り向く。
        /// </summary>
        /// <param name="deltaTime">前回の更新からの経過時間 [秒]</param>
        void TitleCamera::UpdateLaunch(float deltaTime)
        {
            if (!m_targetCar->HasLaunched())
            {
                m_launchTime         = 0.0f;
                const float progress = EaseInOut(m_targetCar->GetWheelspinProgress());
                m_pCamera->SetVerticalFovDegrees(std::lerp(FOV, WHEELSPIN_FOV, progress));
                return;
            }

            constexpr float duration = (std::max)({LAUNCH_FOV_TIME, LAUNCH_PAN_DELAY + LAUNCH_PAN_TIME, LAUNCH_SHAKE_TIME});
            if (m_launchTime >= duration)
            {
                return;
            }

            const float previousProgress = EaseInOut((m_launchTime - LAUNCH_PAN_DELAY) / LAUNCH_PAN_TIME);
            m_launchTime                 = (std::min)(m_launchTime + deltaTime, duration);
            const float fovProgress      = EaseInOut(m_launchTime / LAUNCH_FOV_TIME);
            m_pCamera->SetVerticalFovDegrees(std::lerp(WHEELSPIN_FOV, LAUNCH_FOV, fovProgress));

            if (m_launchTime > LAUNCH_PAN_DELAY)
            {
                const float progress = EaseInOut((m_launchTime - LAUNCH_PAN_DELAY) / LAUNCH_PAN_TIME);
                m_yaw += DirectX::XMConvertToRadians(LAUNCH_PAN_DEGREES) * (progress - previousProgress);
                UpdateLookDirection();
            }
        }

        /// <summary>
        /// 空転に合わせて振動を強め、グリップが戻った瞬間に一度大きく沈んでから揺れを収める。
        /// </summary>
        /// <param name="deltaTime">前回の更新からの経過時間 [秒]</param>
        void TitleCamera::UpdateLaunchShake(float deltaTime)
        {
            const bool spinning  = m_targetCar->IsWheelSpinning();
            const bool launching = m_launchTime > 0.0f && m_launchTime < LAUNCH_SHAKE_TIME;
            if (!spinning && !launching && m_launchShakeTime == 0.0f)
            {
                return;
            }

            Common::Math::Vector3 offset = Common::Math::Vector3::Zero;
            if (spinning || launching)
            {
                m_launchShakeTime += deltaTime;
                const float progress  = m_launchTime / LAUNCH_SHAKE_TIME;
                const float remaining = 1.0f - progress;
                const float strength  = spinning ? EaseInOut(m_targetCar->GetWheelspinProgress()) : remaining * remaining;
                const auto shake      = Math::CalculateLaunchShake(m_launchShakeTime, WHEELSPIN_SHAKE * strength);
                const float drop      = LAUNCH_SHAKE_DEPTH * remaining * remaining * std::sin(DirectX::XM_2PI * progress);
                const Common::Math::Vector3 right(std::cos(m_yaw), 0.0f, -std::sin(m_yaw));
                offset = right * shake.x + Common::Math::Vector3::UnitY * (shake.y - drop);
            }
            else
            {
                m_launchShakeTime = 0.0f;
            }

            // 着地や振り向きで決まった構図を保ち、前フレームからの変位の差だけを加える。
            const auto move     = offset - m_launchShakeOffset;
            m_launchShakeOffset = offset;
            m_pTransform->Translate(move);
            m_pCamera->SetLookAt(m_pCamera->GetLookAt() + move);
        }

        /// <summary>
        /// 現在の角度から視線方向を更新
        /// </summary>
        void TitleCamera::UpdateLookDirection()
        {
            const float cosPitch = std::cos(m_pitch);

            const Common::Math::Vector3 forward(std::sin(m_yaw) * cosPitch, std::sin(m_pitch), std::cos(m_yaw) * cosPitch);
            m_pCamera->SetLookAt(m_pTransform->GetPosition() + forward);
        }
    }  // namespace Object
}  // namespace Game
