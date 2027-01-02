//インクルード=================================================
#include "TimeAttackCamera.h"

#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Transform.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            /// <summary>
            /// 0～1の進行度を、始点と終点で緩やかになるS字カーブ（smoothstep）に変換する
            /// </summary>
            /// <param name="progress">線形な進行度（0～1。範囲外は0～1に丸める）</param>
            /// <returns>イージング後の0～1の値</returns>
            float EaseInOut(float progress)
            {
                const float t = std::clamp(progress, 0.0f, 1.0f);
                return t * t * (3.0f - 2.0f * t);
            }
        }  // namespace

        /// <summary>
        /// スタート演出を初期化する
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        /// <param name="startShot">カウントダウン中に使用するカット</param>
        TimeAttackCamera::TimeAttackCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, StartShot startShot) :
            MainCamera(layer, scene),
            m_startShot(startShot)
        {}

        /// <summary>
        /// 発進時はステージごとのカットから追従位置へ移り、ゴール後は沿道から車の周囲へ回り込む
        /// </summary>
        void TimeAttackCamera::LateUpdate()
        {
            MainCamera::LateUpdate();
            const auto camera = GetPerspectiveCamera();
            const auto car    = GetFollowTarget();
            if (!camera || !car)
            {
                return;
            }
            if (m_finishTime >= 0.0f)
            {
                const auto target  = car->GetPosition();
                const float travel = (std::max)(0.0f, m_finishTime - 0.75f);
                const float angle  = m_finishYaw + 0.85f + travel * 0.18f;
                const Common::Math::Vector3 orbit(std::sin(angle) * 14.0f, 5.5f, std::cos(angle) * 14.0f);
                m_pTransform->SetPosition(Common::Math::Vector3::Lerp(m_tracksidePosition, target + orbit, EaseInOut(travel / 2.0f)));
                camera->SetLookAt(target + Common::Math::Vector3::UnitY * 1.6f);
                camera->SetRadialBlurWidth(0.0f);
            }
            else if (m_startProgress < 1.0f)
            {
                UpdateStartShot(*car, *camera);
            }
        }

        /// <summary>
        /// 車の向きを基準にスタートの構図を決め、GOに合わせて通常の追従位置と注視点に戻す
        /// </summary>
        /// <param name="car">追従する車のトランスフォーム</param>
        /// <param name="camera">注視点を設定するカメラ</param>
        void TimeAttackCamera::UpdateStartShot(const Component::Transform& car, Component::PerspectiveCamera& camera)
        {
            const auto target  = car.GetPosition();
            const auto right   = car.GetRight();
            const auto forward = car.GetForward();
            const auto& up     = Common::Math::Vector3::UnitY;
            const float blend  = EaseInOut(m_startProgress);

            Common::Math::Vector3 position;
            Common::Math::Vector3 lookAt;
            switch (m_startShot)
            {
                case StartShot::Overview:
                    position = target + right * 18.0f - forward * 7.0f + up * 11.0f;
                    lookAt   = target + up * 1.5f;
                    break;

                case StartShot::WheelSide:
                    position = target + right * 9.0f + forward * (5.0f - 12.0f * blend) + up * 1.8f;
                    lookAt   = target + forward * (2.0f - 4.0f * blend) + up * 1.2f;
                    break;

                case StartShot::DuneFlyback:
                {
                    // 着地時の車体の傾きが、遠くの砂丘を映す構図に伝わらないようにする。
                    const float yaw = DirectX::XMConvertToRadians(car.GetRotation().y);
                    const Common::Math::Vector3 heading(std::sin(yaw), 0.0f, std::cos(yaw));
                    const Common::Math::Vector3 side(heading.z, 0.0f, -heading.x);
                    position = target + heading * 82.0f - side * 12.0f + up * 29.0f;
                    lookAt   = target + heading * 160.0f + up * 4.0f;
                    break;
                }
            }

            m_pTransform->SetPosition(Common::Math::Vector3::Lerp(position, m_pTransform->GetPosition(), blend));
            camera.SetLookAt(Common::Math::Vector3::Lerp(lookAt, camera.GetLookAt(), blend));
            camera.SetRadialBlurWidth(0.0f);
        }

        /// <summary>
        /// カウントダウンに合わせてスタート演出の進行度を設定する
        /// </summary>
        /// <param name="progress">演出の進行度（0で開始時の構図、1で通常の追従位置）</param>
        void TimeAttackCamera::SetStartProgress(float progress)
        {
            m_startProgress = std::clamp(progress, 0.0f, 1.0f);
        }

        /// <summary>
        /// 通過した瞬間の車の向きを使い、沿道のカメラ位置を一度だけ決める
        /// </summary>
        /// <param name="seconds">ゴール通過からの経過時間（秒）。負の値はゴール前として扱う</param>
        void TimeAttackCamera::SetFinishTime(float seconds)
        {
            const auto car = GetFollowTarget();
            if (!car)
            {
                return;
            }
            if (m_finishTime < 0.0f)
            {
                m_finishYaw = DirectX::XMConvertToRadians(car->GetRotation().y);
                const Common::Math::Vector3 right(std::cos(m_finishYaw), 0.0f, -std::sin(m_finishYaw));
                const Common::Math::Vector3 forward(std::sin(m_finishYaw), 0.0f, std::cos(m_finishYaw));
                m_tracksidePosition = car->GetPosition() + right * 13.0f + forward * 16.0f + Common::Math::Vector3::UnitY * 5.0f;
            }
            m_finishTime = seconds;
        }
    }  // namespace Object
}  // namespace Game
