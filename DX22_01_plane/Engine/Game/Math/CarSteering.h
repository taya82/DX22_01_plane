#pragma once

#include <SimpleMath.h>
#include <array>
#include <cmath>
#include <cstddef>

#include "Engine/Game/Data/WheelIndex.h"

namespace Game
{
    namespace Math
    {
        /// <summary>
        /// 車輪の物理演算と描画で共用する車軸の配置と操舵角の計算
        /// </summary>
        namespace CarSteering
        {
            inline constexpr std::size_t WHEEL_COUNT = Data::WheelIndex::COUNT;
            inline constexpr float RIGHT_AXLE        = 1.8f;    // 車体のローカルX座標で右側の車軸位置
            inline constexpr float LEFT_AXLE         = -1.72f;  // 車体のローカルX座標で左側の車軸位置
            inline constexpr float FRONT_AXLE        = 2.9f;    // 前輪のローカルZ座標
            inline constexpr float REAR_AXLE         = -2.4f;   // 後輪のローカルZ座標
            inline constexpr float HEIGHT_AXLE       = 1.3f;    // 車体のローカルY座標で車軸の高さ

            inline constexpr float MAX_STEERING_DEGREES = 35.0f;  // 内側前輪の最大舵角

            // 車輪の取り付け位置はWheelIndexの順に並べる。
            inline constexpr std::array<DirectX::SimpleMath::Vector3, WHEEL_COUNT> WHEEL_POSITIONS = {
                DirectX::SimpleMath::Vector3 {RIGHT_AXLE, HEIGHT_AXLE, FRONT_AXLE},
                DirectX::SimpleMath::Vector3 {RIGHT_AXLE, HEIGHT_AXLE, REAR_AXLE},
                DirectX::SimpleMath::Vector3 {LEFT_AXLE, HEIGHT_AXLE, FRONT_AXLE},
                DirectX::SimpleMath::Vector3 {LEFT_AXLE, HEIGHT_AXLE, REAR_AXLE},
            };

            /// <summary>
            /// 後軸の延長線上に共通の旋回中心を持つよう、内側前輪の舵角から各輪の舵角を求める。
            /// </summary>
            /// <param name="innerAngle">内側前輪の操舵角 [rad]</param>
            /// <returns>各輪の操舵角 [rad]</returns>
            [[nodiscard]] inline std::array<float, WHEEL_COUNT> CalculateSteeringAngles(float innerAngle)
            {
                const float curvature   = std::tan(innerAngle) / (FRONT_AXLE - REAR_AXLE);
                const float innerWheelX = innerAngle >= 0.0f ? RIGHT_AXLE : LEFT_AXLE;
                std::array<float, WHEEL_COUNT> angles {};
                for (std::size_t i = 0; i < angles.size(); ++i)
                {
                    const auto& mount = WHEEL_POSITIONS[i];
                    angles[i]         = std::atan2((mount.z - REAR_AXLE) * curvature, 1.0f - (mount.x - innerWheelX) * curvature);
                }
                return angles;
            }
        }  // namespace CarSteering
    }  // namespace Math
}  // namespace Game
