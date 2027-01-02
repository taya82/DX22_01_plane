//インクルード=================================================
#include "DefaultCamera.h"
#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/System/Debug/Logger.h"

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/TimerAPI.h"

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
        void DefaultCamera::OnAwake()
        {
            GameObject::OnAwake();

            m_pCamera = AddComponent<Component::PerspectiveCamera>();
            m_pCamera->RegisterTargetLayers({Core::Layer::DEFAULT, Core::Layer::BACKGROUND, Core::Layer::WORLD_OBJECT});

            m_pTransform->SetPosition(0.0f, 20.0f, -10.0f);

            UpdateLookDirection();
        }

        /// <summary>
        /// カメラの移動操作
        /// </summary>
        void DefaultCamera::Update()
        {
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

            auto& input = API::Input();

            // フォーカスが戻った直後のマウス位置は回転量として扱わない
            if (!m_wasWindowActive)
            {
                input.SetMousePosition(center);
                m_wasWindowActive = true;
                return;
            }

            const POINT cursorPosition = input.GetMousePosition();
            const float mouseX         = static_cast<float>(cursorPosition.x - center.x);
            const float mouseY         = static_cast<float>(cursorPosition.y - center.y);

            // 毎フレーム中央に戻して相対移動量を取得する
            input.SetMousePosition(center);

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

            m_forward = Common::Math::Vector3(std::sin(m_yaw) * cosPitch, std::sin(m_pitch), std::cos(m_yaw) * cosPitch);
            m_forward.Normalize();

            // 左右移動は上下の視線角度に影響されない
            m_right = Common::Math::Vector3(std::cos(m_yaw), 0.0f, -std::sin(m_yaw));
            m_right.Normalize();

            m_pCamera->SetLookAt(GetTransform()->GetPosition() + m_forward);
        }

        /// <summary>
        /// キー入力に応じてカメラを移動
        /// </summary>
        /// <param name="deltaTime">前回の更新からの経過時間</param>
        void DefaultCamera::MoveByKeyInput(float deltaTime)
        {
            Common::Math::Vector3 move = Common::Math::Vector3::Zero;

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
                move -= Common::Math::Vector3::UnitY;
            }
            if (API::Input().IsKeyPress(VK_E))
            {
                move += Common::Math::Vector3::UnitY;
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
