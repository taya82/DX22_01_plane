//インクルード=================================================
#include "PhysicsEventCallback.h"

#include <my/observer_ptr.h>

#include "IPhysicsEventReceiver.h"

namespace System
{
    namespace Physics
    {
        namespace
        {
            /// <summary>
            /// PxShapeに登録された接触イベントの通知先を取得する
            /// </summary>
            /// <param name="shape">通知先を取得するShape</param>
            /// <returns>通知先のポインタ。Shapeまたは通知先が未設定の場合はnullptr</returns>
            IPhysicsEventReceiver* ToReceiver(my::observer_ptr<const physx::PxShape> shape)
            {
                return shape ? static_cast<IPhysicsEventReceiver*>(shape->userData) : nullptr;
            }

            /// <summary>
            /// 通知先にトリガー接触の開始を通知する
            /// </summary>
            /// <param name="self">通知を受け取る対象</param>
            /// <param name="other">接触した相手の通知先</param>
            void InvokeTriggerEnter(my::observer_ptr<IPhysicsEventReceiver> self,
                                    my::observer_ptr<IPhysicsEventReceiver> other)
            {
                if (self && other)
                {
                    self->OnTriggerEnter(*other);
                }
            }

            /// <summary>
            /// 通知先に通常接触の開始を通知する
            /// </summary>
            /// <param name="self">通知を受け取る対象</param>
            /// <param name="other">接触した相手の通知先</param>
            void InvokeCollisionEnter(IPhysicsEventReceiver* self, IPhysicsEventReceiver* other)
            {
                if (self && other)
                {
                    self->OnCollisionEnter(*other);
                }
            }
        }  // namespace

        void PhysicsEventCallback::onConstraintBreak(physx::PxConstraintInfo* constraints, physx::PxU32 count) {}

        void PhysicsEventCallback::onWake(physx::PxActor** actors, physx::PxU32 count) {}

        void PhysicsEventCallback::onSleep(physx::PxActor** actors, physx::PxU32 count) {}

        /// <summary>
        /// PhysXから通常接触の通知を受け取り、接触した両側の通知先に接触開始を通知する
        /// </summary>
        /// <param name="pairHeader">接触ペア全体のActor情報と状態フラグ</param>
        /// <param name="pairs">接触したShapeペアの配列</param>
        /// <param name="nbPairs">pairsの要素数</param>
        void PhysicsEventCallback::onContact(const physx::PxContactPairHeader& pairHeader,
                                             const physx::PxContactPair* pairs,
                                             physx::PxU32 nbPairs)
        {
            for (physx::PxU32 i = 0; i < nbPairs; ++i)
            {
                const auto& pair    = pairs[i];
                const bool removed0 = pair.flags.isSet(physx::PxContactPairFlag::eREMOVED_SHAPE_0)
                                      || pairHeader.flags.isSet(physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_0);
                const bool removed1 = pair.flags.isSet(physx::PxContactPairFlag::eREMOVED_SHAPE_1)
                                      || pairHeader.flags.isSet(physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_1);
                auto* receiver0 = removed0 ? nullptr : ToReceiver(pair.shapes[0]);
                auto* receiver1 = removed1 ? nullptr : ToReceiver(pair.shapes[1]);
                if (removed0 || removed1)
                {
                    continue;
                }
                if (pair.events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_FOUND))
                {
                    InvokeCollisionEnter(receiver0, receiver1);
                    InvokeCollisionEnter(receiver1, receiver0);
                }
            }
        }

        /// <summary>
        /// PhysXからトリガー接触の通知を受け取り、接触した両側の通知先に接触開始を通知する
        /// </summary>
        /// <param name="pairs">接触したトリガーShapeペアの配列</param>
        /// <param name="count">pairsの要素数</param>
        void PhysicsEventCallback::onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count)
        {
            for (physx::PxU32 i = 0; i < count; ++i)
            {
                const physx::PxTriggerPair& pair = pairs[i];
                if (pair.flags.isSet(physx::PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER)
                    || pair.flags.isSet(physx::PxTriggerPairFlag::eREMOVED_SHAPE_OTHER)
                    || pair.status != physx::PxPairFlag::eNOTIFY_TOUCH_FOUND)
                {
                    continue;
                }

                auto* trigger = ToReceiver(pair.triggerShape);
                auto* other   = ToReceiver(pair.otherShape);
                InvokeTriggerEnter(trigger, other);
                InvokeTriggerEnter(other, trigger);
            }
        }

        void PhysicsEventCallback::onAdvance(const physx::PxRigidBody* const* bodyBuffer,
                                             const physx::PxTransform* poseBuffer,
                                             const physx::PxU32 count)
        {}
    }  // namespace Physics
}  // namespace System
