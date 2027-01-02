//インクルード=================================================
#include "TireTrackWriter.h"

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/Car.h"
#include "Rigidbody.h"
#include "Suspension.h"
#include "TireTrackSystem.h"
#include "Transform.h"
#include "WheelCollider.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// タイヤ跡の記録先と接地判定に使う地面の剛体を設定する。
        /// </summary>
        /// <param name="trackSystem">地面に取り付けたタイヤ跡の記録先。nullptrで設定を解除する。</param>
        void TireTrackWriter::SetTrackSystem(my::observer_ptr<TireTrackSystem> trackSystem)
        {
            const auto ground     = trackSystem ? trackSystem->GetOwner() : nullptr;
            const auto groundBody = ground ? ground->FindComponent<Rigidbody>() : nullptr;

            // 地面が変わったときは、以前の接地点からタイヤ跡をつなげない。
            if (m_pTrackSystem != trackSystem || m_pGroundBody != groundBody)
            {
                m_trails = {};
            }
            m_pTrackSystem = trackSystem;
            m_pGroundBody  = groundBody;
        }

        /// <summary>
        /// 再配置前の接地点から復帰地点までタイヤ跡をつなげないようにする。
        /// </summary>
        void TireTrackWriter::OnVehicleReset()
        {
            m_trails = {};
        }

        /// <summary>
        /// 再開時に無効だった区間をまたいで線を引かないよう、各輪の始点を消す。
        /// </summary>
        void TireTrackWriter::OnDisable()
        {
            m_trails = {};
        }

        /// <summary>
        /// サスペンションがこの物理ステップで取得した接地点から、各輪のタイヤ跡を更新する。
        /// </summary>
        void TireTrackWriter::FixedUpdate()
        {
            if (!m_pCar || !m_pTrackSystem || !m_pTrackSystem->IsExistence() || !m_pGroundBody || m_pGroundBody->IsPendingDestroy())
            {
                m_trails = {};
                return;
            }

            const auto actor     = m_pGroundBody->GetActorHandle();
            const auto transform = m_pCar->GetTransform();
            const auto forward   = transform->GetForward();
            const Common::Math::Vector2 heading(forward.x, forward.z);

            const auto& suspensions = m_pCar->GetSuspensions();
            for (std::size_t i = 0; i < suspensions.size(); ++i)
            {
                const auto& suspension = suspensions[i];
                const auto& contact    = suspension->GetState();
                auto& trail            = m_trails[i];

                // 空中や別の物体を通った区間では、次の接地点まで線を引かない。
                const auto centre = suspension->FindTreadContactCentre(actor);
                if (!centre)
                {
                    trail.previous.reset();
                    continue;
                }
                const Common::Math::Vector2 point(centre->x, centre->z);

                // 連続して接地した2点を結ぶ。着地直後は次の更新に備えて始点だけを記録する。
                if (trail.previous && contact.wasGrounded)
                {
                    const float travelSign = (point - *trail.previous).Dot(heading) < 0.0f ? -1.0f : 1.0f;
                    m_pTrackSystem->Stamp(*trail.previous, point, suspension->GetCollider()->GetWidth(), travelSign, trail.treadPhase);
                }
                else
                {
                    trail.treadPhase = 0.0f;
                }

                trail.previous = point;
            }
        }
    }  // namespace Component
}  // namespace Game
