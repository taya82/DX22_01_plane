#pragma once

namespace System
{
    namespace Physics
    {
        /// <summary>
        /// 物理シミュレーションの結果を受け取るインターフェース
        /// </summary>
        class IPhysicsResultReceiver
        {
        public:
            virtual ~IPhysicsResultReceiver() = default;

            virtual void ApplyPhysicsResult() = 0;
        };
    }  // namespace Physics
}  // namespace System