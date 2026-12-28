//インクルード=================================================
#include "TitleCamera.h"
#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Math/CameraShake.h"
#include "Engine/Game/Object/TitleCar.h"
#include "Engine/System/Debug/Logger.h"

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float CAMERA_RIGHT     = 3.0f;   // 車の右側への距離
            constexpr float CAMERA_FRONT     = 8.0f;   // 車の前方への距離（小さいほど車が大きく映る）
            constexpr float CAMERA_HEIGHT    = 3.0f;   // 地面からのカメラの高さ。低めにして迫力を出す
            constexpr float LOOK_AT_HEIGHT   = 3.0f;   // 注視点を高めにして車を下へ、空を広く映す
            constexpr float LOOK_AT_RIGHT    = 4.0f;   // 注視点を画面右へずらし、車を画面左に配置する
            constexpr float FOV              = 55.0f;  // 視野角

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
        void TitleCamera::SetTarget(my::observer_ptr<TitleCar> target, const DSMath::Vector3& landingPosition, bool playLanding)
        {
            m_targetCar         = target;
            m_landingTime       = playLanding ? 0.0f : LANDING_DROP_TIME + LANDING_RETURN_TIME;
            m_launchTime        = 0.0f;
            m_launchShakeTime   = 0.0f;
            m_launchShakeOffset = DSMath::Vector3::Zero;
            if (!m_targetCar)
            {
                return;
            }

            const float direction = DirectX::XMConvertToRadians(m_targetCar->GetTransform()->GetRotation().y);
            const DSMath::Vector3 carForward(std::sin(direction), 0.0f, std::cos(direction));
            const DSMath::Vector3 carRight(std::cos(direction), 0.0f, -std::sin(direction));
            const auto cameraPosition = landingPosition + carRight * CAMERA_RIGHT + carForward * CAMERA_FRONT + DSMath::Vector3::UnitY * CAMERA_HEIGHT;
            // 車へ向く視線に対する画面右方向。車自身の右方向とは異なる。
            auto horizontalView = landingPosition - cameraPosition;
            horizontalView.y    = 0.0f;
            horizontalView.Normalize();
            const DSMath::Vector3 screenRight(horizontalView.z, 0.0f, -horizontalView.x);
            const auto lookAt = landingPosition + DSMath::Vector3::UnitY * LOOK_AT_HEIGHT + screenRight * LOOK_AT_RIGHT;
            m_pTransform->SetPosition(cameraPosition);

            // 初期構図の角度を操作用にも反映し、操作開始時の向きの飛びを防ぐ。
            const auto viewDirection = lookAt - cameraPosition;
            m_yaw                    = std::atan2(viewDirection.x, viewDirection.z);
            m_pitch = std::atan2(viewDirection.y, std::sqrt(viewDirection.x * viewDirection.x + viewDirection.z * viewDirection.z));
            UpdateLookDirection();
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

#ifdef _DEBUG
            if (m_pCamera->IsActiveInHierarchy() && API::Input().IsKeyPress(VK_SHIFT))
            {
                RotateByMouseInput();
                UpdateLookDirection();
                MoveByKeyInput(deltaTime);

                // 移動後のカメラ位置を基準に注視点を更新
                m_pCamera->SetLookAt(GetTransform()->GetPosition() + m_forward);
            }
#endif

            GameObject::Update();

            if (m_pCamera->IsActiveInHierarchy() && API::Input().IsKeyTrigger(VK_P))
            {
                // 位置と注視点を文字列にして、Visual Studioの出力ウィンドウに表示
                const auto& position = m_pTransform->GetPosition();
                const std::string positionText =
                    "Position: X=" + std::to_string(position.x) + ", Y=" + std::to_string(position.y) + ", Z=" + std::to_string(position.z) + "\n";
                System::Debug::Logger::Log(positionText.c_str());

                const auto& lookAt = m_pCamera->GetLookAt();
                const std::string lookAtText =
                    "LookAt: X=" + std::to_string(lookAt.x) + ", Y=" + std::to_string(lookAt.y) + ", Z=" + std::to_string(lookAt.z) + "\n";
                System::Debug::Logger::Log(lookAtText.c_str());
            }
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
            const auto move            = DSMath::Vector3::UnitY * (GetLandingOffset(m_landingTime) - previousOffset);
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

            DSMath::Vector3 offset = DSMath::Vector3::Zero;
            if (spinning || launching)
            {
                m_launchShakeTime += deltaTime;
                const float progress  = m_launchTime / LAUNCH_SHAKE_TIME;
                const float remaining = 1.0f - progress;
                const float strength  = spinning ? EaseInOut(m_targetCar->GetWheelspinProgress()) : remaining * remaining;
                const auto shake      = Math::CalculateLaunchShake(m_launchShakeTime, WHEELSPIN_SHAKE * strength);
                const float drop      = LAUNCH_SHAKE_DEPTH * remaining * remaining * std::sin(DirectX::XM_2PI * progress);
                offset                = m_right * shake.x + DSMath::Vector3::UnitY * (shake.y - drop);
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
        /// マウス入力に応じてカメラの向きを更新
        /// </summary>
        void TitleCamera::RotateByMouseInput()
        {
            HWND window = GetActiveWindow();
            if (!window || GetForegroundWindow() != window)
            {
                m_wasWindowActive = false;
                return;
            }

            RECT clientRect;
            if (!GetClientRect(window, &clientRect))
            {
                return;
            }

            POINT center = {(clientRect.right - clientRect.left) / 2, (clientRect.bottom - clientRect.top) / 2};
            if (!ClientToScreen(window, &center))
            {
                return;
            }

            // フォーカスが戻った直後のマウス位置は回転量として扱わない
            if (!m_wasWindowActive)
            {
                SetCursorPos(center.x, center.y);
                m_wasWindowActive = true;
                return;
            }

            POINT cursorPosition;
            if (!GetCursorPos(&cursorPosition))
            {
                return;
            }

            const float mouseX = static_cast<float>(cursorPosition.x - center.x);
            const float mouseY = static_cast<float>(cursorPosition.y - center.y);

            // 毎フレーム中央に戻して相対移動量を取得する
            SetCursorPos(center.x, center.y);

            m_yaw += mouseX * MOUSE_SENSITIVITY;
            m_pitch -= mouseY * MOUSE_SENSITIVITY;

            constexpr float pitchLimit = DirectX::XMConvertToRadians(89.0f);
            m_pitch                    = std::clamp(m_pitch, -pitchLimit, pitchLimit);
        }

        /// <summary>
        /// 現在の角度から視線方向を更新
        /// </summary>
        void TitleCamera::UpdateLookDirection()
        {
            const float cosPitch = std::cos(m_pitch);

            m_forward = DSMath::Vector3(std::sin(m_yaw) * cosPitch, std::sin(m_pitch), std::cos(m_yaw) * cosPitch);
            m_forward.Normalize();

            // 左右移動は上下の視線角度に影響されない
            m_right = DSMath::Vector3(std::cos(m_yaw), 0.0f, -std::sin(m_yaw));
            m_right.Normalize();

            m_pCamera->SetLookAt(GetTransform()->GetPosition() + m_forward);
        }

        /// <summary>
        /// キー入力に応じてカメラを移動
        /// </summary>
        /// <param name="deltaTime">前回の更新からの経過時間</param>
        void TitleCamera::MoveByKeyInput(float deltaTime)
        {
            DSMath::Vector3 move = DSMath::Vector3::Zero;

            // 視線に対する左右方向
            if (API::Input().IsKeyPress(VK_X))
            {
                move -= m_right;
            }
            if (API::Input().IsKeyPress(VK_V))
            {
                move += m_right;
            }

            // ワールドの上下方向
            if (API::Input().IsKeyPress(VK_Q))
            {
                move -= DSMath::Vector3::UnitY;
            }
            if (API::Input().IsKeyPress(VK_E))
            {
                move += DSMath::Vector3::UnitY;
            }

            // 視線方向
            if (API::Input().IsKeyPress(VK_C))
            {
                move -= m_forward;
            }
            if (API::Input().IsKeyPress(VK_F))
            {
                move += m_forward;
            }

            if (move.LengthSquared() == 0.0f)
            {
                return;
            }

            move.Normalize();
            GetTransform()->Translate(move * MOVE_SPEED * deltaTime);
        }
    }  // namespace Object
}  // namespace Game
