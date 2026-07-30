#include "SuspensionComponent.h"

#include "Rigidbody.h"
#include "Transform.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// サスペンションの設定値を受け取り、コンポーネントを初期化する
        /// </summary>
        /// <param name="settings">サスペンションホイールの設定配列</param>
        SuspensionComponent::SuspensionComponent(const SettingsArray& settings) :
            m_settings(settings)
        {
            // 設定値の妥当性をチェックし、必要に応じて補正する
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                auto& wheel = m_settings[i];
                wheel.restLength          = (std::max)(wheel.restLength, 0.0f);
                wheel.wheelRadius         = (std::max)(wheel.wheelRadius, 0.0f);
                wheel.springStiffness     = (std::max)(wheel.springStiffness, 0.0f);
                wheel.damperCoefficient   = (std::max)(wheel.damperCoefficient, 0.0f);
                wheel.maxForce            = (std::max)(wheel.maxForce, 0.0f);
                m_states[i].currentLength = wheel.restLength;
            }
        }

        /// <summary>
        /// コンポーネントの初期化
        /// </summary>
        void SuspensionComponent::Initialize()
        {
            if (!m_owner)
            {
                return;
            }

            m_pTransform = m_owner->transform();
            m_pRigidbody = m_owner->FindComponent<Rigidbody>();
        }

        /// <summary>
        /// サスペンションの物理計算を行う
        /// </summary>
        void SuspensionComponent::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !m_pRigidbody->pxRigidDynamic())
            {
                return;
            }

            DSMath::Vector3 up = m_pTransform->up();
            if (up.LengthSquared() <= 0.000001f)
            {
                return;
            }
            up.Normalize();

            const DSMath::Vector3 down = -up;
            const DSMath::Vector3 bodyPosition = m_pTransform->position();
            const DSMath::Quaternion bodyRotation = m_pTransform->rotationQuaternion();

            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const SuspensionWheelSettings& settings = m_settings[i];
                SuspensionWheelState& state              = m_states[i];

                state.grounded     = false;
                state.currentLength = settings.restLength;
                state.compression   = 0.0f;
                state.hitNormal     = up;

                const DSMath::Vector3 anchorWorld =
                    bodyPosition + DSMath::Vector3::Transform(settings.localAnchor, bodyRotation);
                const float rayLength = settings.restLength + settings.wheelRadius;
                state.hitPosition     = anchorWorld + down * rayLength;

                const auto hit = API::Physics().Raycast(
                    anchorWorld,
                    down,
                    rayLength,
                    m_pRigidbody->pxRigidDynamic());
                if (!hit)
                {
                    continue;
                }

                state.grounded      = true;
                state.hitPosition   = hit->position;
                state.hitNormal     = hit->normal;
                state.currentLength = std::clamp(
                    hit->distance - settings.wheelRadius,
                    0.0f,
                    settings.restLength);
                state.compression = settings.restLength - state.currentLength;

                const DSMath::Vector3 pointVelocity = m_pRigidbody->velocityAtPosition(anchorWorld);
                const float velocityAlongUp         = pointVelocity.Dot(up);

                // F = kx - cv. Clamp at zero so the suspension never pulls the ground.
                const float forceMagnitude = std::clamp(
                    settings.springStiffness * state.compression
                        - settings.damperCoefficient * velocityAlongUp,
                    0.0f,
                    settings.maxForce);

                if (forceMagnitude > 0.0f)
                {
                    m_pRigidbody->AddForceAtLocalPosition(
                        up * forceMagnitude,
                        settings.localAnchor);
                }
            }
        }
    }  // namespace Component
}  // namespace Game
