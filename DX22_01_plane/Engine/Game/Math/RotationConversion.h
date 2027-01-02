#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Math
    {
        /// <summary>
        /// クォータニオンをオイラー角に変換する内部関数
        /// </summary>
        /// <param name="quaternion">変換するクォータニオン</param>
        [[nodiscard]] inline Common::Math::Vector3 QuaternionToEulerDegrees(const Common::Math::Quaternion& quaternion)
        {
            Common::Math::Matrix r = Common::Math::Matrix::CreateFromQuaternion(quaternion);

            // _32 = -sin(pitch) を利用してピッチを取り出す
            float sinPitch = -r._32;
            sinPitch       = sinPitch > 1.0f ? 1.0f : (sinPitch < -1.0f ? -1.0f : sinPitch);
            float pitch    = asinf(sinPitch);

            float yaw, roll;
            if (fabsf(r._32) < 0.9999f)
            {
                // 通常ケース
                yaw  = atan2f(r._31, r._33);
                roll = atan2f(r._12, r._22);
            }
            else
            {
                // ジンバルロック (pitch ≒ ±90°)：roll を 0 に固定して yaw に統合
                yaw  = atan2f(-r._13, r._11);
                roll = 0.0f;
            }

            return Common::Math::Vector3(DirectX::XMConvertToDegrees(pitch), DirectX::XMConvertToDegrees(yaw), DirectX::XMConvertToDegrees(roll));
        }

        /// <summary>
        /// オイラー角（度数法）をクォータニオンに変換する内部関数
        /// </summary>
        /// <param name="eulerDegrees">オイラー角（度数法）</param>
        /// <returns>クォータニオン</returns>
        [[nodiscard]] inline Common::Math::Quaternion EulerDegreesToQuaternion(const Common::Math::Vector3& eulerDegrees)
        {
            float pitch = DirectX::XMConvertToRadians(eulerDegrees.x);
            float yaw   = DirectX::XMConvertToRadians(eulerDegrees.y);
            float roll  = DirectX::XMConvertToRadians(eulerDegrees.z);
            return Common::Math::Quaternion::CreateFromYawPitchRoll(yaw, pitch, roll);
        }
    }  // namespace Math
}  // namespace Game