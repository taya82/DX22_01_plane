#pragma once

#include <SimpleMath.h>
#include <cstdint>
#include <span>

namespace System
{
    namespace Physics
    {
        struct ContactPoint
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Vector3 normal;  // 相手から通知先へ向く法線
        };

        /// <summary>
        /// 物理の接触イベントを受け取るインターフェース
        /// </summary>
        class IPhysicsEventReceiver
        {
        public:
            virtual ~IPhysicsEventReceiver() = default;

            virtual void OnCollisionEnter(IPhysicsEventReceiver& other) = 0;
            virtual void OnTriggerEnter(IPhysicsEventReceiver& other)   = 0;

            // contactIdは相手のShapeを識別する値。ポインターとして参照しない。
            virtual void OnContactUpdate(std::uintptr_t contactId, std::span<const ContactPoint> contacts) {}
            virtual void OnContactLost(std::uintptr_t contactId) {}
        };
    }  // namespace Physics
}  // namespace System
