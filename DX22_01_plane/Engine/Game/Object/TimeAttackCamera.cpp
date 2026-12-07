//インクルード=================================================
#include "TimeAttackCamera.h"

#include <algorithm>
#include <cmath>

#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Transform.h"

namespace DSMath = DirectX::SimpleMath;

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
        /// 発進時は俯瞰から実際の追従位置へ降り、ゴール後は沿道から車の周囲へ回り込む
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
            const auto target = car->GetPosition();
            if (m_finishTime >= 0.0f)
            {
                const float travel = (std::max)(0.0f, m_finishTime - 0.75f);
                const float angle  = m_finishYaw + 0.85f + travel * 0.18f;
                const DSMath::Vector3 orbit(std::sin(angle) * 14.0f, 5.5f, std::cos(angle) * 14.0f);
                m_pTransform->SetPosition(DSMath::Vector3::Lerp(m_tracksidePosition, target + orbit, EaseInOut(travel / 2.0f)));
                camera->SetLookAt(target + DSMath::Vector3::UnitY * 1.6f);
                camera->SetRadialBlurWidth(0.0f);
            }
            else if (m_startProgress < 1.0f)
            {
                const auto overview = target + car->GetRight() * 18.0f - car->GetForward() * 7.0f + DSMath::Vector3::UnitY * 11.0f;
                const float blend   = EaseInOut(m_startProgress);
                m_pTransform->SetPosition(DSMath::Vector3::Lerp(overview, m_pTransform->GetPosition(), blend));
                camera->SetLookAt(DSMath::Vector3::Lerp(target + DSMath::Vector3::UnitY * 1.5f, camera->GetLookAt(), blend));
                camera->SetRadialBlurWidth(0.0f);
            }
        }

        /// <summary>
        /// 発進時の俯瞰から追従位置へ降りる演出の進行度を設定する
        /// </summary>
        /// <param name="progress">演出の進行度（0で俯瞰、1で通常の追従位置。範囲外は0～1に丸める）</param>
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
                const DSMath::Vector3 right(std::cos(m_finishYaw), 0.0f, -std::sin(m_finishYaw));
                const DSMath::Vector3 forward(std::sin(m_finishYaw), 0.0f, std::cos(m_finishYaw));
                m_tracksidePosition = car->GetPosition() + right * 13.0f + forward * 16.0f + DSMath::Vector3::UnitY * 5.0f;
            }
            m_finishTime = seconds;
        }
    }  // namespace Object
}  // namespace Game
