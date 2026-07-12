//インクルード=================================================
#include "PhysicsEventCallback.h"

#include "engine/game/component/Collider.h"

namespace Game
{
    namespace Physics
    {
        namespace
        {
            /// <summary>
            /// PxShapeから対応するColliderを取得する。
            /// </summary>
            /// <param name="shape">PxShapeのポインタ。</param>
            /// <returns>対応するColliderのポインタ。shapeがnullptrの場合はnullptrを返す。</returns>
            Game::Component::Collider* ToCollider(physx::PxShape* shape)
            {
                return shape ? static_cast<Game::Component::Collider*>(shape->userData) : nullptr;
            }

            /// <summary>
            /// Collider同士のトリガー接触を通知する。
            /// </summary>
            /// <param name="self">通知を受けるCollider。</param>
            /// <param name="other">接触した相手のCollider。</param>
            void InvokeTriggerEnter(Game::Component::Collider* self, Game::Component::Collider* other)
            {
                if (self && other && self->onTriggerEnter)
                {
                    self->onTriggerEnter(other);
                }
            }

            /// <summary>
            /// Collider同士の通常接触を通知する。
            /// </summary>
            /// <param name="self">通知を受けるCollider。</param>
            /// <param name="other">接触した相手のCollider。</param>
            void InvokeCollisionEnter(Game::Component::Collider* self, Game::Component::Collider* other)
            {
                if (self && other && self->onCollisionEnter)
                {
                    self->onCollisionEnter(other);
                }
            }
        }  // namespace

        void PhysicsEventCallback::onConstraintBreak(physx::PxConstraintInfo* constraints, physx::PxU32 count) {}

        void PhysicsEventCallback::onWake(physx::PxActor** actors, physx::PxU32 count) {}

        void PhysicsEventCallback::onSleep(physx::PxActor** actors, physx::PxU32 count) {}

        /// <summary>
        /// PhysXから通常Collider同士の接触通知を受け取り、
        /// 対応するColliderのonCollisionEnterコールバックを呼び出す。
        /// </summary>
        /// <param name="pairHeader">接触ペア全体のActor情報と状態フラグ。</param>
        /// <param name="pairs">接触したShapeペアの配列。</param>
        /// <param name="nbPairs">pairsの要素数。</param>
        void PhysicsEventCallback::onContact(const physx::PxContactPairHeader& pairHeader,
                                             const physx::PxContactPair* pairs,
                                             physx::PxU32 nbPairs)
        {
            if (pairHeader.flags.isSet(physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_0)
                || pairHeader.flags.isSet(physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_1))
            {
                return;
            }

            for (physx::PxU32 i = 0; i < nbPairs; ++i)
            {
                const physx::PxContactPair& pair = pairs[i];

                if (pair.flags.isSet(physx::PxContactPairFlag::eREMOVED_SHAPE_0)
                    || pair.flags.isSet(physx::PxContactPairFlag::eREMOVED_SHAPE_1))
                {
                    continue;
                }

                if (!pair.events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_FOUND))
                {
                    continue;
                }

                auto collider0 = ToCollider(pair.shapes[0]);
                auto collider1 = ToCollider(pair.shapes[1]);

                InvokeCollisionEnter(collider0, collider1);
                InvokeCollisionEnter(collider1, collider0);
            }
        }

        /// <summary>
        /// PhysXからトリガーCollider同士の接触通知を受け取り、
        /// 対応するColliderのonTriggerEnterコールバックを呼び出す。
        /// </summary>
        /// <param name="pairs">接触したトリガーShapeペアの配列。</param>
        /// <param name="count">pairsの要素数。</param>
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

                auto trigger = ToCollider(pair.triggerShape);
                auto other   = ToCollider(pair.otherShape);
                InvokeTriggerEnter(trigger, other);
                InvokeTriggerEnter(other, trigger);
            }
        }

        void PhysicsEventCallback::onAdvance(const physx::PxRigidBody* const* bodyBuffer,
                                             const physx::PxTransform* poseBuffer,
                                             const physx::PxU32 count)
        {}
    }  // namespace Physics
}  // namespace Game