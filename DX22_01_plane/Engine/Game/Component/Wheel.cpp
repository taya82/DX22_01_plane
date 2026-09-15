//インクルード=================================================
#include "Wheel.h"

#include <PxPhysicsAPI.h>
#include <algorithm>
#include <cmath>

#include "Rigidbody.h"
#include "Suspension.h"
#include "Transform.h"
#include "WheelCollider.h"
#include "engine/game/object/GameObject.h"
#include "engine/system/physics/PhysXMathConversion.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>

    #include "engine/system/debug/DebugUI.h"
#endif

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// セッティングを指定する
        /// </summary>
        /// <param name="suspension">このWheelが属するサスペンション</param>
        /// <param name="settings">Wheelの物理特性設定</param>
        Wheel::Wheel(my::observer_ptr<Suspension> suspension, const WheelSettings& settings) :
            m_suspension(suspension),
            m_driveForce(0.0f),
            m_brakeForce(0.0f),
            m_maxSpeed(25.0f),
            m_steeringAngle(0.0f)
        {
            ApplySettings(settings);
        }

        /// <summary>
        /// コンポーネントの初期化
        /// </summary>
        void Wheel::Initialize()
        {
            if (!m_owner)
            {
                return;
            }

            m_rigidbody = m_owner->FindComponent<Rigidbody>();
            m_transform = m_owner->GetTransform();

#ifdef _DEBUG
            m_debugFunctionName = "Wheel Debug##" + std::to_string(GetId());
            System::Debug::DebugUI::RegisterDebugFunction(m_debugFunctionName,
                                                          [this]()
                                                          {
                                                              DrawDebugUI();
                                                          });
#endif
        }

        /// <summary>
        /// コンポーネントの終了処理
        /// </summary>
        void Wheel::Finalize()
        {
#ifdef _DEBUG
            if (!m_debugFunctionName.empty())
            {
                System::Debug::DebugUI::UnregisterDebugFunction(m_debugFunctionName);
            }
            m_debugFunctionName.clear();
#endif

            m_suspension.reset();
            m_rigidbody.reset();
            m_transform.reset();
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
        /// サスペンションが計算した支持力と、このタイヤの摩擦力を適用する。
        /// </summary>
        /// <param name="deltaTime">デルタタイム [秒]</param>
        void Wheel::Simulate(float deltaTime)
        {
            // 状態をリセットする
            m_state.longitudinalSlip = m_state.longitudinalForce = m_state.lateralForce = 0.0f;

            // このWheelの階層が有効で、かつRigidbodyが非キネマティックであれば、力を加える
            const bool isHierarchyActive = IsReady() && IsActiveInHierarchy() && m_rigidbody->IsActiveInHierarchy()
                                           && m_suspension->IsActiveInHierarchy()
                                           && GetCollider()->IsActiveInHierarchy();

            const bool isSimulatable = isHierarchyActive && !m_rigidbody->IsKinematic();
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

            // タイヤの回転速度を駆動・制動トルクから求め、接地していれば摩擦力を加える
            float angularVelocity = CalculateInputRotation(deltaTime);
            if (contact.grounded)
            {
                ApplyTireFriction(deltaTime, angularVelocity);
            }

            // タイヤの回転角度を更新する
            m_state.angularVelocity = angularVelocity;
            m_state.rotationAngle =
                std::remainder(m_state.rotationAngle + angularVelocity * deltaTime, DirectX::XM_2PI);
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

            // 値が有限なら[min, max]の範囲にクランプし、不正値なら既定値にフォールバックする
            const auto sanitizeRange = [](float value, float minValue, float maxValue, float defaultValue) -> float
            {
                return std::isfinite(value) ? std::clamp(value, minValue, maxValue) : defaultValue;
            };

            // タイヤの慣性モーメント: 0以下は物理的に不正なため下限を設ける
            m_settings.tireInertia = sanitizeMin(settings.tireInertia, 0.001f, 3.24f);

            // 前後方向・横方向の剛性: 負値は不正なので下限0でクランプ
            m_settings.longitudinalStiffness = sanitizeMin(settings.longitudinalStiffness, 0.0f, 1800.0f);
            m_settings.lateralStiffness      = sanitizeMin(settings.lateralStiffness, 0.0f, 1800.0f);

            // 支持質量の割合: 0〜1の比率として意味を持つため範囲全体をクランプ
            m_settings.supportedMassFraction = sanitizeRange(settings.supportedMassFraction, 0.001f, 1.0f, 0.25f);
        }

        /// <summary>
        /// 状態をリセットする
        /// </summary>
        void Wheel::ResetState()
        {
            m_state = {};
        }

        /// <summary>
        /// ホイールが準備完了かどうかを判定する
        /// </summary>
        /// <returns>準備完了であればtrue、それ以外はfalse</returns>
        bool Wheel::IsReady() const
        {
            return m_transform && m_rigidbody && m_suspension && m_suspension->GetOwner() == m_owner
                   && m_suspension->IsReady();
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
            m_maxSpeed   = std::isfinite(maxSpeed) ? (std::max)(maxSpeed, 0.01f) : 25.0f;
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
        /// 車体の接地点へ力を加え、動く路面にも同じ位置へ反作用を返す内部関数
        /// </summary>
        /// <param name="force">加える力 [N]</param>
        void Wheel::ApplyContactForce(const DSMath::Vector3& force)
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
        /// <param name="deltaTime">経過時間 [s]</param>
        /// <param name="angularVelocity">タイヤの角速度 [rad/s]</param>
        void Wheel::ApplyTireFriction(float deltaTime, float& angularVelocity)
        {
            const auto& contact = m_suspension->GetState();
            const float radius  = GetCollider()->GetRadius();

            // --- 接地面内の前後・左右方向を求める ---
            // 操舵角を反映したタイヤの前方向を求め、接地法線成分を除いて接平面へ投影する
            auto forward =
                DSMath::Vector3::Transform(DSMath::Vector3(std::sin(m_steeringAngle), 0.0f, std::cos(m_steeringAngle)),
                                           m_transform->GetRotationQuaternion());
            forward -= contact.hitNormal * forward.Dot(contact.hitNormal);
            if (forward.LengthSquared() <= 0.000001f)
            {
                // 前方向が接地法線とほぼ平行(投影すると消える)場合は前後・左右方向を定義できないため中断
                return;
            }
            forward.Normalize();
            const auto right = contact.hitNormal.Cross(forward);

            // --- スリップ速度の計算 ---
            const auto velocity = m_rigidbody->GetVelocityAtPosition(contact.hitPosition) - contact.groundVelocity;
            // タイヤ表面の周速度と、前後方向の並進速度との差(前後スリップ速度)
            const float slip = angularVelocity * radius - velocity.Dot(forward);

            // --- 摩擦力の計算(陰解法) ---
            // このタイヤが分担する車体質量の逆数。supportedMassFractionで荷重分担を近似する
            const float inverseMass =
                1.0f / ((std::max)(m_rigidbody->GetMass(), 0.001f) * m_settings.supportedMassFraction);

            // stiffness * slipVelocity をそのまま力にすると、剛性やdeltaTimeが大きいとき
            // 「力→スリップ変化→力…」で発振してしまう。今フレームの力自身がスリップを
            // どれだけ変化させるかを分母に織り込んだ陰的(implicit)な式で解く。
            const auto solveImplicitFriction =
                [deltaTime](float stiffness, float slipVelocity, float effectiveInverseMass) -> float
            {
                return stiffness * slipVelocity / (1.0f + stiffness * deltaTime * effectiveInverseMass);
            };

            // 前後力: 力はタイヤの回転(radius^2/tireInertia)と車体の並進(inverseMass)の両方を変化させる
            float longitudinal = solveImplicitFriction(m_settings.longitudinalStiffness,
                                                       slip,
                                                       radius * radius / m_settings.tireInertia + inverseMass);
            // 横力: タイヤの回転には影響しないため、変化させるのは車体の並進(inverseMass)のみ
            float lateral = solveImplicitFriction(m_settings.lateralStiffness, -velocity.Dot(right), inverseMass);

            // --- 摩擦円によるクランプ ---
            // 前後力と横力は、サスペンション荷重から求めた摩擦限界を分け合う
            const float frictionLimit = GetCollider()->GetDynamicfriction() * contact.normalLoad;
            const float magnitude     = std::hypot(longitudinal, lateral);
            if (magnitude > frictionLimit && magnitude > 0.0f)
            {
                // 向きを保ったまま、合成力が限界に収まるよう同じ比率で縮小する
                const float scale = frictionLimit / magnitude;
                longitudinal *= scale;
                lateral *= scale;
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
        /// 駆動・制動トルクによる回転速度を求める内部関数
        /// </summary>
        /// <param name="deltaTime">経過時間 [s]</param>
        /// <returns>タイヤの角速度 [rad/s]</returns>
        float Wheel::CalculateInputRotation(float deltaTime) const
        {
            const float radius    = GetCollider()->GetRadius();
            const float direction = m_driveForce >= 0.0f ? 1.0f : -1.0f;

            // タイヤの駆動方向の周速がmaxSpeedに近づくほど駆動トルクを減衰させる速度リミッター
            // (m_maxSpeed以下ではfade=1、m_maxSpeed+1以上でfade=0、その間は線形補間)
            const float fade = std::clamp(m_maxSpeed + 1.0f - m_state.angularVelocity * radius * direction, 0.0f, 1.0f);

            const float driveTorque = m_driveForce * radius * fade;

            // 駆動トルクによる角速度の変化を適用する
            float angularVelocity = m_state.angularVelocity + driveTorque * deltaTime / m_settings.tireInertia;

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
                ImGui::Text("%s | Spin %.2f rad/s | Slip %.2f m/s | Fx %.1f N | Fy %.1f N",
                            GetName().c_str(),
                            m_state.angularVelocity,
                            m_state.longitudinalSlip,
                            m_state.longitudinalForce,
                            m_state.lateralForce);
            }
            ImGui::End();
        }
#endif
    }  // namespace Component
}  // namespace Game
