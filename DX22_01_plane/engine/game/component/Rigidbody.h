#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/System/Physics/IPhysicsResultReceiver.h"
#include "Engine/System/Physics/PhysicsActorHandle.h"
#include "Engine/System/Physics/PxUniquePtr.h"
#include "RigidbodyConstraints.h"

namespace physx
{
    class PxRigidDynamic;
    class PxShape;
}  // namespace physx

namespace Game
{
    namespace Component
    {
        class Transform;

        enum class ForceMode
        {
            FORCE,            // 継続的な力 (質量を考慮する)
            IMPULSE,          // 瞬発的な力 (質量を考慮する)
            VELOCITY_CHANGE,  // 質量無視の瞬発的な速度変更
            ACCELERATION,     // 質量無視の継続的な加速
        };

        /// <summary>
        /// 物理挙動を付与するコンポーネント
        /// 物理状態はPhysX側(PxRigidDynamic)を正とし、重心の調整量は再計算用に保持する
        /// 摩擦・反発係数は接触面(Collider)の性質のため、ここでは持たない
        /// </summary>
        class Rigidbody : public Component, public System::Physics::IPhysicsResultReceiver
        {
            TYPE_INFO(Rigidbody, &Component::s_typeInfo);

        public:
            Rigidbody(Game::Object::GameObject& owner);

            void AddForce(const DirectX::SimpleMath::Vector3& force, ForceMode mode = ForceMode::FORCE);
            void AddForceAtLocalPosition(const DirectX::SimpleMath::Vector3& force,
                                         const DirectX::SimpleMath::Vector3& localPosition,
                                         ForceMode mode = ForceMode::FORCE);

            void AddTorque(const DirectX::SimpleMath::Vector3& torque, ForceMode mode = ForceMode::FORCE);

            void AddConstraints(RigidbodyConstraints constraints);
            void RemoveConstraints(RigidbodyConstraints constraints);
            void ClearConstraints();

            // 現在の質量を維持したまま、アタッチされている全Shapeの形状から慣性テンソルを再計算する
            void RefreshMassAndInertia();

            void MovePosition(const DirectX::SimpleMath::Vector3& position);
            void MoveRotation(const DirectX::SimpleMath::Quaternion& rotation);

            // 指定したShapeをRigidbodyにアタッチする
            [[nodiscard]] bool AttachShape(physx::PxShape& shape);

            // 接続中のShapeを取り外し、残った形状に合わせて慣性を更新する
            void DetachShape(physx::PxShape& shape);

            [[nodiscard]] bool IsKinematic() const;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetVelocity() const -> DirectX::SimpleMath::Vector3;

            [[nodiscard]] auto GetAngularVelocity() const -> DirectX::SimpleMath::Vector3;

            [[nodiscard]] auto GetHorizontalVelocity() const -> DirectX::SimpleMath::Vector3;

            [[nodiscard]] auto GetVelocityAtPosition(const DirectX::SimpleMath::Vector3& worldPosition) const -> DirectX::SimpleMath::Vector3;

            [[nodiscard]] auto GetMass() const -> float;

            [[nodiscard]] auto GetCenterOfMassOffset() const -> DirectX::SimpleMath::Vector3;

            [[nodiscard]] auto GetDrag() const -> float;

            [[nodiscard]] auto GetActorHandle() const -> System::Physics::PhysicsActorHandle;

            [[nodiscard]] RigidbodyConstraints GetConstraints() const;

            // --- セッター ---

            void SetPose(const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Quaternion& rotation);

            void SetVelocity(const DirectX::SimpleMath::Vector3& velocity);

            void SetAngularVelocity(const DirectX::SimpleMath::Vector3& angularVelocity);

            void SetMaxAngularVelocity(float speed);

            void SetMaxDepenetrationVelocity(float speed);

            void SetUseGravity(bool use);

            void SetMass(float mass);

            // 当たり判定を動かさず、重心のみ調整する。ゼロで形状由来の重心に戻す。
            void SetCenterOfMassOffset(const DirectX::SimpleMath::Vector3& offset);

            void SetDrag(float drag);

            void SetAngularDrag(float drag);

            void SetSolverIterations(unsigned int position, unsigned int velocity);

            void SetUseSpeculativeCCD(bool enabled);

            void SetKinematic(bool isKinematic);

            void SetConstraints(RigidbodyConstraints constraints);

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            System::Physics::PxUniquePtr<physx::PxRigidDynamic> m_pRigidDynamic;

            DirectX::SimpleMath::Vector3 m_centerOfMassOffset {0.0f, 0.0f, 0.0f};

            DirectX::SimpleMath::Vector3 m_kinematicTargetPosition;
            DirectX::SimpleMath::Quaternion m_kinematicTargetRotation;
            bool m_hasKinematicTarget;

            RigidbodyConstraints m_constraints;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

        private:
            void ApplyPose(const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Quaternion& rotation);
            void ApplyConstraints();
            void ApplyPhysicsResult() override;

#ifdef _DEBUG
            // 全Rigidbodyの重心を表示するデバッグ機能
            void RegisterDebugDraw();
            void UnregisterDebugDraw();
            void DebugDraw(float radius) const;
            static void DebugDrawMenu();
            static void DebugDrawAll(const System::Scene::Scene& scene);
#endif
        };
    }  // namespace Component
}  // namespace Game
