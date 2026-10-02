//インクルード=================================================
#include "MainCamera.h"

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
        namespace
        {
            constexpr float TPS_DISTANCE = 8.0f;
            constexpr float TPS_HEIGHT   = 4.0f;
            constexpr float FOLLOW_SPEED = 6.0f;

            constexpr float BONNET_OFFSET_FWD = 5.5f;
            constexpr float BONNET_OFFSET_UP  = 11.0f;

            constexpr float TPS_LOOK_HEIGHT = 3.0f;
            constexpr float VIEW_DISTANCE   = 1000.0f;

            DSMath::Vector3 CalculationTPSIdealPosition(const DSMath::Vector3& targetPos, float direction)
            {
                const auto forward = DSMath::Vector3(std::sin(direction), 0.0f, std::cos(direction));

                DSMath::Vector3 pos = targetPos;
                pos -= forward * TPS_DISTANCE;
                pos.y += TPS_HEIGHT;

                return pos;
            }
        }  // namespace

        /// <summary>
        /// レイヤーを設定とメンバ変数の初期化
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        MainCamera::MainCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_isBonnetView(false)
        {}

        /// <summary>
        /// カメラコンポーネントの追加
        /// </summary>
        void MainCamera::Initialize()
        {
            GameObject::Initialize();

            m_camera = AddComponent<Component::PerspectiveCamera>();
            m_camera->RegisterTargetLayers({Core::Layer::DEFAULT, Core::Layer::WORLD_OBJECT});

            m_pTransform->SetPosition(DSMath::Vector3(0.0f, 20.0f, 0.0f));
        }

        /// <summary>
        /// カメラの追従処理
        /// </summary>
        void MainCamera::LateUpdate()
        {
            if (!m_camera || !m_targetTransform)
            {
                GameObject::LateUpdate();
                return;
            }

            const float dt = API::Timer().GetDeltaTime();

            const DSMath::Vector3 targetPos = m_targetTransform->GetPosition();
            const float targetDirection     = DirectX::XMConvertToRadians(m_targetTransform->GetRotation().y);

            // 視点切り替え
            if (API::Input().IsKeyTrigger(VK_J))
            {
                m_isBonnetView = !m_isBonnetView;

                // TPS に戻った瞬間だけワープさせる
                if (!m_isBonnetView)
                {
                    const auto pos = CalculationTPSIdealPosition(targetPos, targetDirection);
                    m_pTransform->SetPosition(pos);
                }
            }

            DSMath::Vector3 lookAtTarget;

            if (m_isBonnetView)
            {
                const auto forward = DSMath::Vector3(std::sin(targetDirection), 0.0f, std::cos(targetDirection));

                // ボンネット視点のカメラ位置
                DSMath::Vector3 pos = targetPos;
                pos += forward * BONNET_OFFSET_FWD;
                pos.y += BONNET_OFFSET_UP;

                m_pTransform->SetPosition(pos);

                // ボンネット視点では進行方向の遠くを見る
                lookAtTarget   = pos + forward * VIEW_DISTANCE;
                lookAtTarget.y = pos.y;
            }
            else
            {
                // TPS 視点の追従
                const DSMath::Vector3 idealPos = CalculationTPSIdealPosition(targetPos, targetDirection);

                DSMath::Vector3 pos = DSMath::Vector3::Lerp(m_pTransform->GetPosition(), idealPos, FOLLOW_SPEED * dt);

                m_pTransform->SetPosition(pos);

                // 水平距離の強制補正
                DSMath::Vector3 vToCam = m_pTransform->GetPosition() - targetPos;

                const float currentY = m_pTransform->GetPosition().y;
                vToCam.y             = 0.0f;

                if (vToCam.LengthSquared() > 0.001f)
                {
                    vToCam.Normalize();
                    vToCam *= TPS_DISTANCE;

                    m_pTransform->SetPosition(targetPos.x + vToCam.x, currentY, targetPos.z + vToCam.z);
                }

                // TPS 視点ではターゲットより少し上を見る
                lookAtTarget = targetPos;
                lookAtTarget.y += TPS_LOOK_HEIGHT;
            }

            m_camera->SetLookAt(lookAtTarget);

            GameObject::LateUpdate();
        }
    }  // namespace Object
}  // namespace Game
