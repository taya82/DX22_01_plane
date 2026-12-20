//インクルード=================================================
#include "TireTrackEmitter.h"

#include "DesertRenderer.h"
#include "Engine/Game/Object/Car.h"
#include "Rigidbody.h"
#include "Suspension.h"
#include "Transform.h"
#include "WheelCollider.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 接地を調べる車両と、タイヤ跡を描画する地形を設定する。
        /// </summary>
        /// <param name="owner">このコンポーネントを取り付ける車両</param>
        /// <param name="surface">走行シーンが指定する砂地の描画先</param>
        TireTrackEmitter::TireTrackEmitter(Game::Object::GameObject& owner, my::observer_ptr<DesertRenderer> surface) :
            Component(owner),
            m_pSurface(surface),
            m_trails {}
        {}

        /// <summary>
        /// 接地相手の照合に使う地形側の参照を取得する。
        /// </summary>
        void TireTrackEmitter::OnAwake()
        {
            if (m_pSurface)
            {
                const auto ground = m_pSurface->GetOwner();
                m_pGroundBody     = ground->FindComponent<Rigidbody>();
            }
        }

        /// <summary>
        /// 再開時に無効だった区間をまたいで線を引かないよう、各輪の始点を消す。
        /// </summary>
        void TireTrackEmitter::OnDisable()
        {
            m_trails = {};
        }

        /// <summary>
        /// サスペンションがこの物理ステップで取得した接地点から、各輪のタイヤ跡を更新する。
        /// </summary>
        void TireTrackEmitter::FixedUpdate()
        {
            if (!m_pCar || !m_pSurface || !m_pSurface->IsExistence() || !m_pGroundBody || m_pGroundBody->IsPendingDestroy())
            {
                m_trails = {};
                return;
            }

            const auto actor     = m_pGroundBody->GetActorHandle();
            const auto transform = m_pCar->GetTransform();
            const auto forward   = transform->GetForward();
            const DSMath::Vector2 heading(forward.x, forward.z);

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
                const DSMath::Vector2 point(centre->x, centre->z);

                // 連続して接地した2点を結ぶ。着地直後は次の更新に備えて始点だけを記録する。
                if (trail.previous && contact.wasGrounded)
                {
                    const float travelSign = (point - *trail.previous).Dot(heading) < 0.0f ? -1.0f : 1.0f;
                    m_pSurface->Stamp(*trail.previous, point, suspension->GetCollider()->GetWidth(), travelSign, trail.treadPhase);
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
