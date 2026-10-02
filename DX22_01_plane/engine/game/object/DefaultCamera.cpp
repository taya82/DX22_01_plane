//インクルード=================================================
#include "DefaultCamera.h"
#include <Windows.h>

#include <algorithm>
#include <cmath>

#include "engine/game/component/PerspectiveCamera.h"
#include "engine/game/component/Transform.h"

// API
#include "engine/api/InputManagerAPI.h"
#include "engine/api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// レイヤーを設定
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        DefaultCamera::DefaultCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// カメラコンポーネントの追加
        /// </summary>
        void DefaultCamera::Initialize()
        {
            GameObject::Initialize();

            m_pCamera = AddComponent<Component::PerspectiveCamera>();
            m_pCamera->RegisterTargetLayers({Core::Layer::DEFAULT, Core::Layer::WORLD_OBJECT});

            m_pTransform->SetPosition(0.0f, 20.0f, -10.0f);

            UpdateLookDirection();
        }

        /// <summary>
        /// カメラの移動操作
        /// </summary>
        void DefaultCamera::Update()
        {
            if (m_pCamera->IsActiveInHierarchy() && API::Input().IsKeyPress(VK_SHIFT))
            {
                const float deltaTime = API::Timer().GetDeltaTime();

                RotateByMouseInput();
                UpdateLookDirection();
                MoveByKeyInput(deltaTime);

                // 移動後のカメラ位置を基準に注視点を更新
                m_pCamera->SetLookAt(GetTransform()->GetPosition() + m_forward);
            }

            GameObject::Update();
        }

        /// <summary>
        /// マウス入力に応じてカメラの向きを更新
        /// </summary>
        void DefaultCamera::RotateByMouseInput()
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
        void DefaultCamera::UpdateLookDirection()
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
        void DefaultCamera::MoveByKeyInput(float deltaTime)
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
