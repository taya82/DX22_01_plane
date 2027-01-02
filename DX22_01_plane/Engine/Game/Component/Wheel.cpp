//インクルード=================================================
#include "Wheel.h"

#include <PxPhysicsAPI.h>
#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/GameObject.h"
#include "Engine/System/Physics/PhysXMathConversion.h"
#include "Rigidbody.h"
#include "Suspension.h"
#include "Transform.h"
#include "WheelCollider.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>

    #include "Engine/System/UI/Renderer.h"
#endif

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float WHEEL_RADIUS = 0.75f;  // ホイール半径（ローカルYZ平面）
            constexpr float WHEEL_WIDTH  = 0.7f;   // ホイール幅（ローカルX軸方向）

            constexpr float DEFAULT_MAX_SPEED = 25.0f;  // 駆動指示がないときの上限速度 [m/s]

            constexpr float LAUNCH_MAX_GRIP_SCALE = 3.0f;  // 前進の発進補助中に使える前後グリップの最大倍率

            constexpr float BRAKE_GRIP_RECOVERY_TIME = 0.08f;  // 制動開始時に前輪の横力が戻るまでの時間 [秒]

            // 全速度域で旋回の強さに応じて後輪の横グリップを抑え、前輪は通常の摩擦限界を保つ。
            constexpr float CORNERING_START_ACCELERATION = 1.0f;   // 効果が出始める旋回加速度 [m/s^2]
            constexpr float CORNERING_FULL_ACCELERATION  = 6.0f;   // 効果が最大になる旋回加速度 [m/s^2]
            constexpr float REAR_MIN_LATERAL_GRIP_SCALE  = 0.55f;  // 旋回時の後輪の横グリップ倍率の下限

            /// <summary>
            /// ある接地点への単位力積が、別の接地点の速度をどれだけ変えるかを求める
            /// </summary>
            /// <param name="body">剛体</param>
            /// <param name="source">力を加える接地点</param>
            /// <param name="direction">力の方向</param>
            /// <param name="target">速度を求める接地点</param>
            /// <returns>速度の変化量</returns>
            physx::PxVec3 CalculatePointResponse(const physx::PxRigidDynamic* body,
                                                 const physx::PxVec3& source,
                                                 const physx::PxVec3& direction,
                                                 const physx::PxVec3& target)
            {
                if (!body || (body->getRigidBodyFlags() & physx::PxRigidBodyFlag::eKINEMATIC)
                    || (body->getActorFlags() & physx::PxActorFlag::eDISABLE_SIMULATION))
                {
                    return physx::PxVec3(0);
                }

                const auto center = body->getGlobalPose() * body->getCMassLocalPose();
                const auto locks  = body->getRigidDynamicLockFlags();
                const physx::PxVec3 linearMask(locks & physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_X ? 0.0f : 1.0f,
                                               locks & physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Y ? 0.0f : 1.0f,
                                               locks & physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Z ? 0.0f : 1.0f);
                const physx::PxVec3 angularMask(locks & physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_X ? 0.0f : 1.0f,
                                                locks & physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y ? 0.0f : 1.0f,
                                                locks & physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z ? 0.0f : 1.0f);

                const auto torque          = (source - center.p).cross(direction).multiply(angularMask);
                const auto localTorque     = center.q.rotateInv(torque);
                const auto angularVelocity = center.q.rotate(body->getMassSpaceInvInertiaTensor().multiply(localTorque)).multiply(angularMask);
                return direction.multiply(linearMask) * body->getInvMass() + angularVelocity.cross(target - center.p);
            }
        }  // namespace

        /// <summary>
        /// セッティングを指定する
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="wheelName">Wheelの名前</param>
        /// <param name="isFront">前輪かどうか</param>
        /// <param name="settings">Wheelの物理特性設定</param>
        Wheel::Wheel(Game::Object::GameObject& owner, std::string_view wheelName, bool isFront, const WheelSettings& settings) :
            Component(owner),
            m_driveForce(0.0f),
            m_brakeForce(0.0f),
            m_maxSpeed(DEFAULT_MAX_SPEED),
            m_steeringAngle(0.0f),
            m_wasBrakingOnGround(false),
            m_brakeGripScale(1.0f),
            m_isFront(isFront)
        {
            SetName(std::string(wheelName));
            ApplySettings(settings);
        }

        /// <summary>
        /// コンポーネントの初期化
        /// </summary>
        void Wheel::OnAwake()
        {
            if (!m_owner)
            {
                return;
            }

            m_rigidbody = m_owner->FindComponent<Rigidbody>();
            m_transform = m_owner->GetTransform();

            // コライダーの追加
            const auto collider = m_owner->AddComponent<WheelCollider>();
            collider->SetRadius(WHEEL_RADIUS);
            collider->SetWidth(WHEEL_WIDTH);
            collider->SetStaticFriction(0.8f);
            collider->SetDynamicFriction(0.7f);

            // この車輪専用のサスペンションを追加する
            m_suspension = m_owner->AddComponent<Suspension>(collider, m_settings.mountPosition, m_isFront);
            m_suspension->SetName(GetName() + " Suspension");

#ifdef _DEBUG
            m_debugFunctionName = "Wheel Debug##" + std::to_string(GetId());
            System::UI::RegisterPanel(m_debugFunctionName,
                                      [this]()
                                      {
                                          DrawDebugUI();
                                      });
#endif
        }

        /// <summary>
        /// コンポーネントの終了処理
        /// </summary>
        void Wheel::OnDestroy()
        {
            Deactivation();
#ifdef _DEBUG
            if (!m_debugFunctionName.empty())
            {
                System::UI::UnregisterPanel(m_debugFunctionName);
            }
            m_debugFunctionName.clear();
#endif

            m_suspension.reset();
            m_rigidbody.reset();
            m_transform.reset();
            Component::OnDestroy();
        }

        /// <summary>
        /// コンポーネントが有効化されたときに状態をリセットする
        /// </summary>
        void Wheel::OnEnable()
        {
            ResetState();
        }

        /// <summary>
        /// コンポーネントが無効化されたときに状態をリセットする
        /// </summary>
        void Wheel::OnDisable()
        {
            ResetState();
            m_driveForce = m_brakeForce = 0.0f;
        }

        /// <summary>
        /// 車体の横速度補正と全輪のシミュレーションを順に実行する。
        /// </summary>
        /// <param name="wheels">接地・アンチロール計算済みの全輪（車体への登録順）</param>
        /// <param name="deltaTime">固定更新間隔 [秒]</param>
        /// <param name="assistAcceleration">全輪に配分する発進補助の要求加速度 [m/s^2]。前進が正</param>
        void Wheel::SimulateVehicle(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime, float assistAcceleration)
        {
            // 車体の要求加速度を力に換算し、通常の駆動力と同じく全輪に均等配分する。
            float assistForce = 0.0f;
            for (const auto wheel : wheels)
            {
                if (wheel->IsReady())
                {
                    if (std::isfinite(assistAcceleration))
                    {
                        assistForce = wheel->m_rigidbody->GetMass() * assistAcceleration / static_cast<float>(wheels.size());
                    }

                    wheel->ApplyVehicleLateralCorrection(wheels, deltaTime);
                    break;
                }
            }

            // 全輪が同じ補正後の速度を参照するよう、補正と各輪の更新を分離する。
            for (const auto wheel : wheels)
            {
                wheel->Simulate(wheels, deltaTime, assistForce);
            }
        }

        /// <summary>
        /// サスペンションが計算した支持力と、このタイヤの摩擦力を適用する。
        /// </summary>
        /// <param name="wheels">同じ車体に属する全輪</param>
        /// <param name="deltaTime">デルタタイム [秒]</param>
        /// <param name="assistForce">この車輪に配分した発進補助の駆動力 [N]</param>
        void Wheel::Simulate(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime, float assistForce)
        {
            // 制動開始直前の横力を保持してから、このステップの状態をリセットする。
            const float previousLateralForce = m_state.lateralForce;
            m_state.longitudinalSlip         = 0.0f;
            m_state.longitudinalForce        = 0.0f;
            m_state.lateralForce             = 0.0f;

            // このWheelの階層が有効で、かつRigidbodyが非キネマティックであれば、力を加える
            const bool isHierarchyActive = IsReady() && IsActiveInHierarchy() && m_rigidbody->IsActiveInHierarchy()
                                           && m_suspension->IsActiveInHierarchy() && GetCollider()->IsActiveInHierarchy();

            const bool isSimulatable    = isHierarchyActive && !m_rigidbody->IsKinematic();
            const bool isDeltaTimeValid = std::isfinite(deltaTime) && deltaTime > 0.0f;

            // シミュレーション可能でない場合、またはデルタタイムが不正な場合は処理を中断する
            if (!isSimulatable || !isDeltaTimeValid)
            {
                return;
            }

            // サスペンションの接地計算結果を取得し、接地していれば支持力を加える
            const auto& contact = m_suspension->GetState();
            if (contact.grounded)
            {
                ApplyContactForce(contact.hitNormal * contact.normalLoad);
            }

            // 制動開始時に空転を取り除いても、前輪の横力だけが一瞬で最大にならないようにする。
            // 短い入力でも、ブレーキを離した後まで同じ速度で上限を戻す。
            if (m_isFront && m_brakeForce > 0.0f && !m_wasBrakingOnGround && contact.grounded)
            {
                const float frictionLimit = GetCollider()->GetDynamicfriction() * contact.normalLoad;
                m_brakeGripScale          = frictionLimit > 0.0f ? std::clamp(std::abs(previousLateralForce) / frictionLimit, 0.0f, 1.0f) : 1.0f;
            }
            m_brakeGripScale = (std::min)(m_brakeGripScale + deltaTime / BRAKE_GRIP_RECOVERY_TIME, 1.0f);

            // タイヤの回転速度を駆動・制動トルクから求め、接地していれば摩擦力を加える
            float angularVelocity = CalculateInputRotation(deltaTime, assistForce);
            if (contact.grounded)
            {
                ApplyTireFriction(wheels, deltaTime, angularVelocity, assistForce);
            }

            // タイヤの回転角度を更新する
            m_state.angularVelocity = angularVelocity;
            m_state.rotationAngle   = std::remainder(m_state.rotationAngle + angularVelocity * deltaTime, DirectX::XM_2PI);
            m_wasBrakingOnGround    = m_brakeForce > 0.0f && contact.grounded && contact.normalLoad > 0.0f;
        }

        /// <summary>
        /// 各輪の横グリップ倍率を確定し、接地荷重に応じて車体の横速度を補正する。
        /// </summary>
        /// <param name="wheels">車体に取り付けられた全車輪</param>
        /// <param name="deltaTime">固定更新間隔 [秒]</param>
        void Wheel::ApplyVehicleLateralCorrection(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime)
        {
            if (!IsReady() || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                return;
            }

            const float rearGripScale            = CalculateRearGripScale(wheels);
            float totalLoad                      = 0.0f;
            float weightedAmount                 = 0.0f;
            Common::Math::Vector3 normal         = Common::Math::Vector3::Zero;
            Common::Math::Vector3 groundVelocity = Common::Math::Vector3::Zero;
            for (const auto wheel : wheels)
            {
                wheel->m_state.lateralGripScale = wheel->m_isFront ? 1.0f : rearGripScale;

                Common::Math::Vector3 forward, right;
                if (!wheel->TryGetFrictionDirections(forward, right))
                {
                    continue;
                }
                const auto& contact = wheel->m_suspension->GetState();
                totalLoad += contact.normalLoad;
                weightedAmount += wheel->m_settings.lateralCorrection * wheel->m_state.lateralGripScale * contact.normalLoad;
                normal += contact.hitNormal * contact.normalLoad;
                groundVelocity += contact.groundVelocity * contact.normalLoad;
            }
            // 非接地・無効・キネマティックな車体には適用しない。
            if (totalLoad <= 0.0f || weightedAmount <= 0.0f || normal.LengthSquared() <= 0.000001f)
            {
                return;
            }

            normal.Normalize();
            auto forward = m_transform->GetForward();
            forward -= normal * forward.Dot(normal);
            if (forward.LengthSquared() <= 0.000001f)
            {
                return;
            }
            forward.Normalize();
            auto right = normal.Cross(forward);
            right.Normalize();
            groundVelocity /= totalLoad;

            // 60Hzでamountの割合だけ除去する減衰。1は全除去、0は上で戻る。
            // 車輪ごとに繰り返さず1回だけ適用し、物理更新の刻みが変わっても効き方を保つ。
            const float amount       = std::clamp(weightedAmount / totalLoad, 0.0f, 1.0f);
            const float correction   = 1.0f - std::pow(1.0f - amount, deltaTime * 60.0f);
            const auto velocity      = m_rigidbody->GetVelocity();
            const float lateralSpeed = (velocity - groundVelocity).Dot(right);
            // 摩擦力ではなく速度補正。前後・路面法線方向の速度と角速度は維持する。
            m_rigidbody->SetVelocity(velocity - right * (lateralSpeed * correction));
        }

        /// <summary>
        /// ホイールの設定を適用する
        /// </summary>
        /// <param name="settings">適用する設定</param>
        void Wheel::ApplySettings(const WheelSettings& settings)
        {
            // 値が有限なら下限でクランプし、NaN/Inf等の不正値なら既定値にフォールバックする
            const auto sanitizeMin = [](float value, float minValue, float defaultValue) -> float
            {
                return std::isfinite(value) ? (std::max)(value, minValue) : defaultValue;
            };

            const auto& position       = settings.mountPosition;
            const bool isValidPosition = std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z);

            // 取付位置を設定する
            m_settings.mountPosition = isValidPosition ? position : Common::Math::Vector3::Zero;

            // タイヤの慣性モーメント: 0以下は物理的に不正なため下限を設ける
            m_settings.tireInertia = sanitizeMin(settings.tireInertia, 0.001f, 3.24f);

            // 前後・横方向の剛性は下限0、横方向の補正量は[0, 1]でクランプ
            SetLongitudinalStiffness(settings.longitudinalStiffness);
            SetLateralStiffness(settings.lateralStiffness);
            SetLateralCorrection(settings.lateralCorrection);

            // サスペンションが生成済みなら、取付位置を反映する
            if (m_suspension)
            {
                m_suspension->SetLocalAnchor(m_settings.mountPosition);
            }
        }

        /// <summary>
        /// 車輪の回転や接地時の制動に関する状態をリセットする。
        /// </summary>
        void Wheel::ResetState()
        {
            m_state              = {};
            m_wasBrakingOnGround = false;
            m_brakeGripScale     = 1.0f;
        }

        /// <summary>
        /// 車輪の回転状態を保ったまま、操舵角、駆動力、制動力、上限速度を初期値に戻す。
        /// </summary>
        void Wheel::ResetCommands()
        {
            SetSteeringAngle(0.0f);
            SetDriveForces(0.0f, 0.0f, DEFAULT_MAX_SPEED);
        }

        /// <summary>
        /// ホイールが準備完了かどうかを判定する
        /// </summary>
        /// <returns>準備完了であればtrue、それ以外はfalse</returns>
        bool Wheel::IsReady() const
        {
            return m_transform && m_rigidbody && m_suspension && m_suspension->GetOwner() == m_owner && m_suspension->IsReady();
        }

        /// <summary>
        /// ホイールの状態を取得する
        /// </summary>
        /// <returns>ホイールの状態への参照</returns>
        const WheelState& Wheel::GetState() const
        {
            return m_state;
        }

        /// <summary>
        /// ホイールの設定を取得する
        /// </summary>
        /// <returns>ホイールの設定への参照</returns>
        const WheelSettings& Wheel::GetSettings() const
        {
            return m_settings;
        }

        /// <summary>
        /// ホイールのサスペンションを取得する
        /// </summary>
        /// <returns>ホイールのサスペンションへの参照</returns>
        my::observer_ptr<Suspension> Wheel::GetSuspension() const
        {
            return m_suspension;
        }

        /// <summary>
        /// ホイールのコライダーを取得する
        /// </summary>
        /// <returns>ホイールのコライダーへの参照</returns>
        my::observer_ptr<WheelCollider> Wheel::GetCollider() const
        {
            return m_suspension ? m_suspension->GetCollider() : nullptr;
        }

        /// <summary>
        /// ホイールの駆動力と制動力、最大速度を設定する
        /// </summary>
        /// <param name="driveForce">駆動力 [N]</param>
        /// <param name="brakeForce">制動力 [N]</param>
        /// <param name="maxSpeed">最大速度 [m/s]</param>
        void Wheel::SetDriveForces(float driveForce, float brakeForce, float maxSpeed)
        {
            m_driveForce = std::isfinite(driveForce) ? driveForce : 0.0f;
            m_brakeForce = std::isfinite(brakeForce) ? (std::max)(brakeForce, 0.0f) : 0.0f;
            m_maxSpeed   = std::isfinite(maxSpeed) ? (std::max)(maxSpeed, 0.01f) : DEFAULT_MAX_SPEED;
        }

        /// <summary>
        /// ホイールの操舵角を設定する
        /// </summary>
        /// <param name="radians">操舵角 [rad]</param>
        void Wheel::SetSteeringAngle(float radians)
        {
            if (!std::isfinite(radians))
            {
                return;
            }

            m_steeringAngle = radians;
            if (const auto collider = GetCollider())
            {
                collider->ApplySteeringAngle(radians);
            }
        }

        /// <summary>
        /// 前後方向の剛性を設定する。負値は0、非有限値は既定値へ戻す。
        /// </summary>
        /// <param name="stiffness">前後の滑りに対する摩擦力の係数 [N s/m]</param>
        void Wheel::SetLongitudinalStiffness(float stiffness)
        {
            m_settings.longitudinalStiffness = std::isfinite(stiffness) ? (std::max)(stiffness, 0.0f) : 1800.0f;
        }

        /// <summary>
        /// 横剛性を設定する。負値は0、非有限値は既定値へ戻す。
        /// </summary>
        /// <param name="stiffness">横滑りに対する摩擦力の係数 [N s/m]</param>
        void Wheel::SetLateralStiffness(float stiffness)
        {
            m_settings.lateralStiffness = std::isfinite(stiffness) ? (std::max)(stiffness, 0.0f) : 1800.0f;
        }

        /// <summary>
        /// 横速度の補正量を設定する。非有限値は既定値へ戻す。
        /// </summary>
        /// <param name="amount">補正量 [0, 1]。0=補正なし、1=補正時に横速度を全除去。</param>
        void Wheel::SetLateralCorrection(float amount)
        {
            m_settings.lateralCorrection = std::isfinite(amount) ? std::clamp(amount, 0.0f, 1.0f) : 1.0f;
        }

        /// <summary>
        /// 車体の接地点へ力を加え、動く路面にも同じ位置へ反作用を返す内部関数
        /// </summary>
        /// <param name="force">加える力 [N]</param>
        void Wheel::ApplyContactForce(const Common::Math::Vector3& force)
        {
            const auto& contact = m_suspension->GetState();
            const auto position = System::Physics::ToPxVec3(contact.hitPosition);
            const auto pxForce  = System::Physics::ToPxVec3(force);
            const auto body     = m_rigidbody->GetActorHandle().GetActor()->is<physx::PxRigidDynamic>();

            // 車体に力を加える
            physx::PxRigidBodyExt::addForceAtPos(*body, pxForce, position);

            // 路面に反作用を加える
            const auto ground = contact.groundActor.GetActor();
            if (const auto dynamic = ground ? ground->is<physx::PxRigidDynamic>() : nullptr)
            {
                if (!(dynamic->getRigidBodyFlags() & physx::PxRigidBodyFlag::eKINEMATIC)
                    && !(dynamic->getActorFlags() & physx::PxActorFlag::eDISABLE_SIMULATION))
                {
                    physx::PxRigidBodyExt::addForceAtPos(*dynamic, -pxForce, position);
                }
            }
        }

        /// <summary>
        /// 周速度と路面に対する速度の差を摩擦力へ変換し、反作用でタイヤ回転を更新する内部関数
        /// </summary>
        /// <param name="wheels">同じ車体に属する全輪</param>
        /// <param name="deltaTime">経過時間 [s]</param>
        /// <param name="angularVelocity">タイヤの角速度 [rad/s]</param>
        /// <param name="assistForce">この車輪に配分した発進補助の駆動力 [N]</param>
        void Wheel::ApplyTireFriction(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime, float& angularVelocity, float assistForce)
        {
            const auto& contact = m_suspension->GetState();
            const float radius  = GetCollider()->GetRadius();

            Common::Math::Vector3 forward, right;
            if (!TryGetFrictionDirections(forward, right))
            {
                return;
            }

            // --- スリップ速度の計算 ---
            const auto velocity = m_rigidbody->GetVelocityAtPosition(contact.hitPosition) - contact.groundVelocity;
            // タイヤ表面の周速度と、前後方向の並進速度との差(前後スリップ速度)
            const float slip = angularVelocity * radius - velocity.Dot(forward);

            // 各輪が同じ更新前の速度を参照するため、自輪だけの有効質量では
            // 全輪の合力による速度変化を過小評価する。全接地輪の応答から上限を求める。
            const auto responseBounds = CalculateFrictionResponseBounds(wheels, forward, right);
            const auto solveFriction  = [deltaTime](float stiffness, float slipVelocity, float inverseMassBound)
            {
                // 実際の応答以上の値を分母に使い、剛性を上げても修正力の過剰な増加を抑える。
                return stiffness * slipVelocity / (1.0f + stiffness * deltaTime * inverseMassBound);
            };
            float longitudinal = solveFriction(m_settings.longitudinalStiffness, slip, responseBounds.x);
            float lateral      = solveFriction(m_settings.lateralStiffness, -velocity.Dot(right), responseBounds.y);

            // 摩擦楕円の前後方向には発進補助、横方向には旋回時の倍率を反映する。
            const float frictionLimit = GetCollider()->GetDynamicfriction() * contact.normalLoad;
            const float launchScale   = longitudinal > 0.0f ? CalculateLaunchGripScale(assistForce, frictionLimit) : 1.0f;
            const float magnitude     = std::hypot(longitudinal / launchScale, lateral / m_state.lateralGripScale);
            if (magnitude > frictionLimit && magnitude > 0.0f)
            {
                const float scale = frictionLimit / magnitude;
                longitudinal *= scale;
                lateral *= scale;
            }

            // 摩擦楕円で求めた制動力を維持し、横力の立ち上がりだけを制限する。
            if (m_brakeGripScale < 1.0f)
            {
                const float lateralLimit = frictionLimit * m_brakeGripScale;
                lateral                  = std::clamp(lateral, -lateralLimit, lateralLimit);
            }

            // --- 結果の反映 ---
            m_state.longitudinalSlip  = slip;
            m_state.longitudinalForce = longitudinal;
            m_state.lateralForce      = lateral;

            ApplyContactForce(forward * longitudinal + right * lateral);

            // 前後力の反作用トルクをタイヤの回転速度に反映する(作用・反作用)
            angularVelocity -= longitudinal * radius * deltaTime / m_settings.tireInertia;
        }

        /// <summary>
        /// 摩擦力を適用できる接地輪の、路面に沿う前後・左右方向を求める内部関数
        /// </summary>
        /// <param name="forward">前後方向の単位ベクトル</param>
        /// <param name="right">左右方向の単位ベクトル</param>
        /// <returns>摩擦力を適用できる場合はtrue、それ以外はfalse</returns>
        bool Wheel::TryGetFrictionDirections(Common::Math::Vector3& forward, Common::Math::Vector3& right) const
        {
            if (!IsReady() || !IsActiveInHierarchy() || !m_rigidbody->IsActiveInHierarchy() || m_rigidbody->IsKinematic()
                || !m_suspension->IsActiveInHierarchy() || !GetCollider()->IsActiveInHierarchy())
            {
                return false;
            }
            const auto& contact = m_suspension->GetState();
            if (!contact.grounded || contact.normalLoad <= 0.0f)
            {
                return false;
            }
            forward = Common::Math::Vector3::Transform(Common::Math::Vector3(std::sin(m_steeringAngle), 0.0f, std::cos(m_steeringAngle)),
                                                       m_transform->GetRotationQuaternion());
            forward -= contact.hitNormal * forward.Dot(contact.hitNormal);
            if (forward.LengthSquared() <= 0.000001f)
            {
                return false;
            }
            forward.Normalize();
            right = contact.hitNormal.Cross(forward);
            right.Normalize();
            return true;
        }

        /// <summary>
        /// 全輪の摩擦力積による接地速度の変化を、応答行列の絶対行和で保守的に見積もる内部関数
        /// </summary>
        /// <param name="wheels">同じ車体に属する全輪</param>
        /// <param name="forward">前後方向の単位ベクトル</param>
        /// <param name="right">左右方向の単位ベクトル</param>
        /// <returns>前後・左右方向の摩擦力による接地速度の変化の上限</returns>
        Common::Math::Vector2 Wheel::CalculateFrictionResponseBounds(std::span<const my::observer_ptr<Wheel>> wheels,
                                                                     const Common::Math::Vector3& forward,
                                                                     const Common::Math::Vector3& right) const
        {
            const auto& contact    = m_suspension->GetState();
            const auto position    = System::Physics::ToPxVec3(contact.hitPosition);
            const auto forwardPx   = System::Physics::ToPxVec3(forward);
            const auto rightPx     = System::Physics::ToPxVec3(right);
            const auto body        = m_rigidbody->GetActorHandle().GetActor()->is<physx::PxRigidDynamic>();
            const auto groundActor = contact.groundActor.GetActor();
            const auto ground      = groundActor ? groundActor->is<physx::PxRigidDynamic>() : nullptr;

            // 前後方向では、反作用トルクによる自輪の周速度変化も加わる。
            const float radius         = GetCollider()->GetRadius();
            float longitudinalResponse = m_settings.longitudinalStiffness > 0.0f ? radius * radius / m_settings.tireInertia : 0.0f;
            float lateralResponse      = 0.0f;
            for (const auto wheel : wheels)
            {
                Common::Math::Vector3 otherForward, otherRight;
                if (!wheel->TryGetFrictionDirections(otherForward, otherRight))
                {
                    continue;
                }
                const auto& otherContact      = wheel->m_suspension->GetState();
                const auto source             = System::Physics::ToPxVec3(otherContact.hitPosition);
                const auto accumulateResponse = [&](const Common::Math::Vector3& direction)
                {
                    const auto directionPx = System::Physics::ToPxVec3(direction);
                    auto response          = CalculatePointResponse(body, source, directionPx, position);
                    if (groundActor == otherContact.groundActor.GetActor())
                    {
                        // 同じ動く路面への反作用も、相対速度の変化に加算する。
                        response += CalculatePointResponse(ground, source, directionPx, position);
                    }
                    longitudinalResponse += std::abs(forwardPx.dot(response));
                    lateralResponse += std::abs(rightPx.dot(response));
                };
                if (wheel->m_settings.longitudinalStiffness > 0.0f)
                {
                    accumulateResponse(otherForward);
                }
                if (wheel->m_settings.lateralStiffness > 0.0f)
                {
                    accumulateResponse(otherRight);
                }
            }
            // 前後・左右の連成も含む上限。横速度の補正はこの計算の前に完了している。
            return {longitudinalResponse, lateralResponse};
        }

        /// <summary>
        /// 前進の発進補助に必要な分だけ、接地輪の前後グリップ倍率を上げる。
        /// </summary>
        /// <param name="assistForce">この車輪に配分した発進補助の駆動力 [N]</param>
        /// <param name="frictionLimit">通常の荷重と動摩擦係数から求めた摩擦限界 [N]</param>
        /// <returns>前進方向のグリップ倍率</returns>
        float Wheel::CalculateLaunchGripScale(float assistForce, float frictionLimit) const
        {
            if (assistForce <= 0.0f || m_driveForce <= 0.0f || m_brakeForce > 0.0f || frictionLimit <= 0.0f)
            {
                return 1.0f;
            }

            return 1.0f + (std::min)(assistForce / frictionLimit, LAUNCH_MAX_GRIP_SCALE - 1.0f);
        }

        /// <summary>
        /// 接地している前後輪の舵角と車体の旋回速度から、後輪の横グリップ倍率を求める。
        /// </summary>
        /// <param name="wheels">車体に取り付けられた全車輪</param>
        /// <returns>後輪の横グリップ倍率</returns>
        float Wheel::CalculateRearGripScale(std::span<const my::observer_ptr<Wheel>> wheels) const
        {
            float position[2]   = {};
            float steering[2]   = {};
            int count[2]        = {};
            auto groundVelocity = Common::Math::Vector3::Zero;
            for (const auto wheel : wheels)
            {
                Common::Math::Vector3 forward, right;
                if (!wheel->TryGetFrictionDirections(forward, right))
                {
                    continue;
                }
                const int axle = wheel->m_isFront ? 0 : 1;
                position[axle] += wheel->m_settings.mountPosition.z;
                steering[axle] += wheel->m_steeringAngle;
                groundVelocity += wheel->m_suspension->GetState().groundVelocity;
                ++count[axle];
            }

            // 前後いずれかの車軸が浮いている間は通常のグリップを使う。
            if (count[0] == 0 || count[1] == 0)
            {
                return 1.0f;
            }
            for (int axle = 0; axle < 2; ++axle)
            {
                position[axle] /= count[axle];
                steering[axle] /= count[axle];
            }
            groundVelocity /= static_cast<float>(count[0] + count[1]);
            const float speed     = (m_rigidbody->GetVelocity() - groundVelocity).Dot(m_transform->GetForward());
            const float wheelbase = std::abs(position[0] - position[1]);
            if (wheelbase < 0.01f)
            {
                return 1.0f;
            }

            // 操舵からの要求と実際の旋回の両方を使い、ハンドルを戻した瞬間のグリップ復帰を抑える。
            const float steer        = std::clamp(steering[0] - steering[1], -1.2f, 1.2f);
            const float yawRate      = m_rigidbody->GetAngularVelocity().Dot(m_transform->GetUp());
            const float acceleration = (std::max)(speed * speed * std::abs(std::tan(steer)) / wheelbase, std::abs(speed * yawRate));
            if (!std::isfinite(acceleration))
            {
                return 1.0f;
            }

            const float ratio =
                std::clamp((acceleration - CORNERING_START_ACCELERATION) / (CORNERING_FULL_ACCELERATION - CORNERING_START_ACCELERATION), 0.0f, 1.0f);
            const float cornering = ratio * ratio * (3.0f - 2.0f * ratio);
            return std::lerp(1.0f, REAR_MIN_LATERAL_GRIP_SCALE, cornering);
        }

        /// <summary>
        /// 駆動・制動トルクによる回転速度を求める内部関数
        /// </summary>
        /// <param name="deltaTime">経過時間 [s]</param>
        /// <param name="assistForce">この車輪に配分した発進補助の駆動力 [N]</param>
        /// <returns>タイヤの角速度 [rad/s]</returns>
        float Wheel::CalculateInputRotation(float deltaTime, float assistForce) const
        {
            const float radius    = GetCollider()->GetRadius();
            const float direction = m_driveForce >= 0.0f ? 1.0f : -1.0f;

            // タイヤの駆動方向の周速がmaxSpeedに近づくほど駆動トルクを減衰させる速度リミッター
            // (m_maxSpeed以下ではfade=1、m_maxSpeed+1以上でfade=0、その間は線形補間)
            const float fade = std::clamp(m_maxSpeed + 1.0f - m_state.angularVelocity * radius * direction, 0.0f, 1.0f);

            // 発進補助は接地中の駆動輪だけに加える。荷重の抜けた車輪を補助で空転させない。
            float driveForce    = m_driveForce;
            const auto& contact = m_suspension->GetState();
            if (contact.grounded && m_brakeForce == 0.0f && assistForce * m_driveForce > 0.0f)
            {
                const float frictionLimit = GetCollider()->GetDynamicfriction() * contact.normalLoad;
                const float gripForce     = frictionLimit * CalculateLaunchGripScale(assistForce, frictionLimit);
                const float remaining     = (std::max)(gripForce - std::abs(m_driveForce), 0.0f);
                driveForce += direction * (std::min)(std::abs(assistForce), remaining);
            }

            const float driveTorque = driveForce * radius * fade;

            // 駆動トルクによる角速度の変化を適用する
            float angularVelocity = m_state.angularVelocity + driveTorque * deltaTime / m_settings.tireInertia;

            // 制動開始時に左右の空転差が残ると、片輪だけが車体を押し続ける。
            // 接地して制動する最初の1ステップだけ、各輪の接地点の速度を超える空転分を取り除く。
            if (m_brakeForce > 0.0f && !m_wasBrakingOnGround)
            {
                Common::Math::Vector3 forward, right;
                if (TryGetFrictionDirections(forward, right))
                {
                    const auto velocity                = m_rigidbody->GetVelocityAtPosition(contact.hitPosition) - contact.groundVelocity;
                    const float rollingAngularVelocity = velocity.Dot(forward) / radius;
                    if (angularVelocity * rollingAngularVelocity > 0.0f && std::abs(angularVelocity) > std::abs(rollingAngularVelocity))
                    {
                        angularVelocity = rollingAngularVelocity;
                    }
                }
            }

            // 制動トルクが1フレームで角速度を変化させうる最大量を求める
            const float brakeDelta = m_brakeForce * radius * deltaTime / m_settings.tireInertia;

            // 角速度をbrakeDelta分だけ0に近づける。0を飛び越えて逆回転させないようclampする
            angularVelocity -= std::clamp(angularVelocity, -brakeDelta, brakeDelta);

            return angularVelocity;
        }

#ifdef _DEBUG
        /// <summary>
        /// デバッグ用のUIを描画する
        /// </summary>
        void Wheel::DrawDebugUI()
        {
            if (ImGui::Begin("Wheel Debug"))
            {
                ImGui::Text("%s | Spin %.2f rad/s | Slip %.2f m/s | Fx %.1f N | Fy %.1f N | Lateral correction %.2f",
                            GetName().c_str(),
                            m_state.angularVelocity,
                            m_state.longitudinalSlip,
                            m_state.longitudinalForce,
                            m_state.lateralForce,
                            m_settings.lateralCorrection);
                ImGui::Text("Lateral grip scale: %.2f", m_state.lateralGripScale);
            }
            ImGui::End();
        }
#endif
    }  // namespace Component
}  // namespace Game
