//インクルード=================================================
#include "CarRecovery.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "CarBodyCollider.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/GameObject.h"
#include "Engine/System/Physics/PhysXMathConversion.h"
#include "Rigidbody.h"
#include "Transform.h"

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/PhysicsManagerAPI.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float HOLD_SECONDS      = 1.0f;  // 手動復帰に必要な長押し時間 [s]
            constexpr float WARNING_SECONDS   = 2.0f;  // 横転から案内表示まで [s]
            constexpr float COUNTDOWN_SECONDS = 5.0f;  // 案内表示から自動復帰まで [s]
            constexpr float AUTO_SECONDS      = WARNING_SECONDS + COUNTDOWN_SECONDS;
            constexpr float COOLDOWN_SECONDS  = 1.0f;  // 復帰直後の再判定を防ぐ時間 [s]

            constexpr float OVERTURNED_UP = 0.3f;  // 車体の上方向とワールド上方向の内積
            constexpr float MAX_SPEED     = 3.0f;  // 横転後に静止したとみなす速度 [m/s]
            constexpr float MAX_SPIN      = 1.0f;  // 同じく角速度 [rad/s]
        }  // namespace

        /// <summary>
        /// コース外周の壁に合わせて場外判定の範囲を設定する
        /// </summary>
        /// <param name="owner">操作する車</param>
        /// <param name="wallDistance">原点から外周の壁までの距離 [m]</param>
        /// <param name="minHeight">場外落下とみなす高さ [m]</param>
        CarRecovery::CarRecovery(Game::Object::GameObject& owner, float wallDistance, float minHeight) :
            Component(owner),
            m_wallDistance(wallDistance),
            m_minHeight(minHeight)
        {}

        /// <summary>
        /// 横転判定と復帰地点の検索に使う車体の剛体を取得する
        /// </summary>
        void CarRecovery::OnAwake()
        {
            m_pRigidbody = m_owner->FindComponent<Rigidbody>();
            if (!m_pRigidbody)
            {
                throw std::runtime_error("Car recovery requires a rigidbody");
            }
        }

        /// <summary>
        /// 走行シーンから操作可能な間だけ呼び出す。場外では姿勢や経過時間を問わず復帰する
        /// </summary>
        /// <param name="dt">デルタタイム [s]</param>
        /// <returns>このフレームで復帰する場合はtrue</returns>
        bool CarRecovery::UpdateRecovery(float dt)
        {
            const auto transform = m_owner->GetTransform();
            const auto position  = transform->GetPosition();
            const bool outside   = std::abs(position.x) > m_wallDistance || std::abs(position.z) > m_wallDistance || position.y < m_minHeight;
            auto& input          = API::Input();
            const bool held      = input.IsKeyPress(VK_O) || input.IsButtonPress(XINPUT_X);
            if (!held)
            {
                m_waitForRelease = false;
            }

            m_cooldown = (std::max)(0.0f, m_cooldown - dt);
            if (!outside)
            {
                if (m_cooldown > 0.0f || input.IsGameplayInputBlocked())
                {
                    m_holdTime = 0.0f;
                    return false;
                }

                // ジャンプや回転中は待ち、自然に起き上がったら自動復帰を取り消す。
                const bool overturned = transform->GetUp().y < OVERTURNED_UP && m_pRigidbody->GetVelocity().LengthSquared() < MAX_SPEED * MAX_SPEED
                                        && m_pRigidbody->GetAngularVelocity().LengthSquared() < MAX_SPIN * MAX_SPIN;
                m_overturnedTime      = overturned ? m_overturnedTime + dt : 0.0f;
                m_holdTime            = held && !m_waitForRelease ? m_holdTime + dt : 0.0f;
                if (m_overturnedTime < AUTO_SECONDS && m_holdTime < HOLD_SECONDS)
                {
                    return false;
                }
            }

            m_overturnedTime = 0.0f;
            m_holdTime       = 0.0f;
            m_cooldown       = COOLDOWN_SECONDS;
            m_waitForRelease = held;
            return true;
        }

        /// <summary>
        /// 車体の幅と長さに合わせた箱を下ろし、坂でも車体が埋まらない高さを求める
        /// </summary>
        /// <param name="position">復帰候補の位置</param>
        /// <param name="yaw">車の向き（度）</param>
        /// <returns>地面の少し上の復帰地点。壁際や急斜面では空</returns>
        std::optional<Data::RecoveryPoint> CarRecovery::FindGroundPoint(const Common::Math::Vector3& position, float yaw) const
        {
            constexpr float WALL_MARGIN  = 5.0f;
            constexpr float SEARCH_RANGE = 20.0f;
            constexpr float CLEARANCE    = 0.4f;
            if (std::abs(position.x) > m_wallDistance - WALL_MARGIN || std::abs(position.z) > m_wallDistance - WALL_MARGIN)
            {
                return std::nullopt;
            }

            const physx::PxBoxGeometry box(CarBodyCollider::HALF_WIDTH, 0.1f, CarBodyCollider::HALF_LENGTH);
            const auto rotation = Common::Math::Quaternion::CreateFromAxisAngle(Common::Math::Vector3::UnitY, DirectX::XMConvertToRadians(yaw));
            const auto origin   = position + Common::Math::Vector3::UnitY * SEARCH_RANGE;
            const auto pose     = System::Physics::ToPxTransform(origin, rotation);
            const auto hit      = API::Physics().Sweep(box, pose, -Common::Math::Vector3::UnitY, SEARCH_RANGE * 2.0f, m_pRigidbody->GetActorHandle());
            if (!hit || hit->distance <= 0.0f || hit->normal.y < 0.7f)
            {
                return std::nullopt;
            }

            const float height = origin.y - hit->distance - box.halfExtents.y + CLEARANCE;
            return Data::RecoveryPoint {{position.x, height, position.z}, yaw};
        }

        /// <summary>
        /// 手動復帰の長押しゲージの進行度を取得する
        /// </summary>
        /// <returns>長押しの割合 [0, 1]</returns>
        float CarRecovery::GetHoldProgress() const
        {
            return m_holdTime / HOLD_SECONDS;
        }

        /// <summary>
        /// 横転が続いているときだけ自動復帰の残り時間を表示する
        /// </summary>
        /// <returns>案内中は残り秒数、それ以外は0</returns>
        float CarRecovery::GetAutoRecoverySeconds() const
        {
            return m_overturnedTime >= WARNING_SECONDS ? AUTO_SECONDS - m_overturnedTime : 0.0f;
        }
    }  // namespace Component
}  // namespace Game
