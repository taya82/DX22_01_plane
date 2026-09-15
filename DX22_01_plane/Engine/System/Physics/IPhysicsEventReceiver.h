#pragma once

namespace System
{
    namespace Physics
    {
        /// <summary>
        /// 物理の接触イベントを受け取るインターフェース
        /// </summary>
        class IPhysicsEventReceiver
        {
        public:
            virtual ~IPhysicsEventReceiver() = default;

            virtual void OnCollisionEnter(IPhysicsEventReceiver& other) = 0;
            virtual void OnTriggerEnter(IPhysicsEventReceiver& other)   = 0;
        };
    }  // namespace Physics
}  // namespace System
