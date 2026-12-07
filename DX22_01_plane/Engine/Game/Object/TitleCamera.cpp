//インクルード=================================================
#include "TitleCamera.h"
#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Transform.h"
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
            constexpr float LANDING_GROUND_Y = 12.0f;  // 着地点の地面の高さ
            constexpr float CAMERA_RIGHT     = 3.0f;   // 車の右側への距離
            constexpr float CAMERA_FRONT     = 8.0f;   // 車の前方への距離（小さいほど車が大きく映る）
            constexpr float CAMERA_HEIGHT    = 3.0f;   // 地面からのカメラの高さ。低めにして迫力を出す
            constexpr float LOOK_AT_HEIGHT   = 3.0f;   // 注視点を高めにして車を下へ、空を広く映す
            constexpr float LOOK_AT_RIGHT    = 4.0f;   // 注視点を画面右へずらし、車を画面左に配置する
            constexpr float FOV              = 55.0f;  // 視野角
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
        /// カメラの移動操作
        /// </summary>
        void TitleCamera::Update()
        {
            // 車の水平位置と向きを初回だけ参照し、着地点を右前方から映す。
            // 落下開始時の車の高さは使用せず、落下中もカメラと注視点を固定する。
            if (!m_initialPositionApplied && m_targetTransform)
            {
                auto landingPosition = m_targetTransform->GetPosition();
                landingPosition.y    = LANDING_GROUND_Y;

                const float direction = DirectX::XMConvertToRadians(m_targetTransform->GetRotation().y);
                const DSMath::Vector3 carForward(std::sin(direction), 0.0f, std::cos(direction));
                const DSMath::Vector3 carRight(std::cos(direction), 0.0f, -std::sin(direction));
                const auto cameraPosition =
                    landingPosition + carRight * CAMERA_RIGHT + carForward * CAMERA_FRONT + DSMath::Vector3::UnitY * CAMERA_HEIGHT;
                // 車へ向く視線に対する画面右方向。車自身の右方向とは異なる。
                auto horizontalView = landingPosition - cameraPosition;
                horizontalView.y    = 0.0f;
                if (horizontalView.LengthSquared() <= 1.0e-6f)
                {
                    horizontalView = -carForward;
                }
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
                m_initialPositionApplied = true;
            }

#ifdef _DEBUG

            if (m_pCamera->IsActiveInHierarchy() && API::Input().IsKeyPress(VK_SHIFT))
            {
                const float deltaTime = API::Timer().GetDeltaTime();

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
