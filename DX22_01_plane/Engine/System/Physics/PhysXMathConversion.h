#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>

namespace System
{
    namespace Physics
    {
        /// <summary>
        /// PhysX の PxVec3 を DirectX::SimpleMath::Vector3 に変換する
        /// </summary>
        /// <param name="value">変換する PxVec3</param>
        /// <returns>変換後の DirectX::SimpleMath::Vector3</returns>
        [[nodiscard]] inline DirectX::SimpleMath::Vector3 ToVector3(const physx::PxVec3& value)
        {
            return DirectX::SimpleMath::Vector3(value.x, value.y, value.z);
        }

        /// <summary>
        /// PxVec3 を DirectX::SimpleMath::Vector3を PhysX の PxVec3 に変数する
        /// </summary>
        /// <param name="value"></param>
        /// <returns></returns>
        [[nodiscard]] inline physx::PxVec3 ToPxVec3(const DirectX::SimpleMath::Vector3& value)
        {
            return physx::PxVec3(value.x, value.y, value.z);
        }

        /// <summary>
        /// PhysX の PxQuat を DirectX::SimpleMath::Quaternion に変換する
        /// </summary>
        /// <param name="value">変換する PxQuat</param>
        /// <returns>変換後の DirectX::SimpleMath::Quaternion</returns>
        [[nodiscard]] inline DirectX::SimpleMath::Quaternion ToQuaternion(const physx::PxQuat& value)
        {
            return DirectX::SimpleMath::Quaternion(value.x, value.y, value.z, value.w);
        }

        /// <summary>
        /// DirectX::SimpleMath::Quaternion を PhysX の PxQuat に変換する
        /// </summary>
        /// <param name="value">変換する DirectX::SimpleMath::Quaternion</param>
        /// <returns>変換後の PxQuat</returns>
        [[nodiscard]] inline physx::PxQuat ToPxQuat(const DirectX::SimpleMath::Quaternion& value)
        {
            return physx::PxQuat(value.x, value.y, value.z, value.w);
        }

        /// <summary>
        /// DirectX::SimpleMath::Vector3 と DirectX::SimpleMath::Quaternion を PhysX の PxTransform に変換する
        /// </summary>
        /// <param name="position">変換する位置ベクトル</param>
        /// <param name="rotation">変換する回転クォータニオン</param>
        /// <returns>変換後の PxTransform</returns>
        [[nodiscard]] inline physx::PxTransform ToPxTransform(const DirectX::SimpleMath::Vector3& position,
                                                              const DirectX::SimpleMath::Quaternion& rotation)
        {
            return physx::PxTransform(ToPxVec3(position), ToPxQuat(rotation));
        }
    }  // namespace Physics
}  // namespace System