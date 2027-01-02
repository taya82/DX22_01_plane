#pragma once

#include <PxPhysicsAPI.h>

#include "Engine/Common/Math/MathTypes.h"

namespace System
{
    namespace Physics
    {
        /// <summary>
        /// PhysX の PxVec3 を Common::Math::Vector3 に変換する
        /// </summary>
        /// <param name="value">変換する PxVec3</param>
        /// <returns>変換後の Common::Math::Vector3</returns>
        [[nodiscard]] inline Common::Math::Vector3 ToVector3(const physx::PxVec3& value)
        {
            return Common::Math::Vector3(value.x, value.y, value.z);
        }

        /// <summary>
        /// Common::Math::Vector3 を PhysX の PxVec3 に変換する
        /// </summary>
        /// <param name="value">変換する Common::Math::Vector3</param>
        /// <returns>変換後の PxVec3</returns>
        [[nodiscard]] inline physx::PxVec3 ToPxVec3(const Common::Math::Vector3& value)
        {
            return physx::PxVec3(value.x, value.y, value.z);
        }

        /// <summary>
        /// PhysX の PxQuat を Common::Math::Quaternion に変換する
        /// </summary>
        /// <param name="value">変換する PxQuat</param>
        /// <returns>変換後の Common::Math::Quaternion</returns>
        [[nodiscard]] inline Common::Math::Quaternion ToQuaternion(const physx::PxQuat& value)
        {
            return Common::Math::Quaternion(value.x, value.y, value.z, value.w);
        }

        /// <summary>
        /// Common::Math::Quaternion を PhysX の PxQuat に変換する
        /// </summary>
        /// <param name="value">変換する Common::Math::Quaternion</param>
        /// <returns>変換後の PxQuat</returns>
        [[nodiscard]] inline physx::PxQuat ToPxQuat(const Common::Math::Quaternion& value)
        {
            return physx::PxQuat(value.x, value.y, value.z, value.w);
        }

        /// <summary>
        /// Common::Math::Vector3 と Common::Math::Quaternion を PhysX の PxTransform に変換する
        /// </summary>
        /// <param name="position">変換する位置ベクトル</param>
        /// <param name="rotation">変換する回転クォータニオン</param>
        /// <returns>変換後の PxTransform</returns>
        [[nodiscard]] inline physx::PxTransform ToPxTransform(const Common::Math::Vector3& position, const Common::Math::Quaternion& rotation)
        {
            return physx::PxTransform(ToPxVec3(position), ToPxQuat(rotation));
        }
    }  // namespace Physics
}  // namespace System