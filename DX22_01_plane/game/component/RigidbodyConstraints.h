#pragma once

#include <cstdint>

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// Rigidbody の制約を表す列挙型
        /// </summary>
        enum class RigidbodyConstraints : uint8_t
        {
            None            = 0,
            FreezePositionX = 1 << 0,                                               // X 軸方向の移動を固定
            FreezePositionY = 1 << 1,                                               // Y 軸方向の移動を固定
            FreezePositionZ = 1 << 2,                                               // Z 軸方向の移動を固定
            FreezeRotationX = 1 << 3,                                               // X 軸周りの回転を固定
            FreezeRotationY = 1 << 4,                                               // Y 軸周りの回転を固定
            FreezeRotationZ = 1 << 5,                                               // Z 軸周りの回転を固定
            FreezePosition  = FreezePositionX | FreezePositionY | FreezePositionZ,  // 位置の移動をすべて固定
            FreezeRotation  = FreezeRotationX | FreezeRotationY | FreezeRotationZ,  // 回転をすべて固定
            FreezeAll       = FreezePosition | FreezeRotation,                      // 位置と回転の両方を固定
        };

        // --- Constraints のビット演算子オーバーロード ---

        inline RigidbodyConstraints operator|(RigidbodyConstraints lhs, RigidbodyConstraints rhs)
        {
            return static_cast<RigidbodyConstraints>(static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs));
        }

        inline RigidbodyConstraints operator&(RigidbodyConstraints lhs, RigidbodyConstraints rhs)
        {
            return static_cast<RigidbodyConstraints>(static_cast<uint8_t>(lhs) & static_cast<uint8_t>(rhs));
        }

        inline RigidbodyConstraints operator~(RigidbodyConstraints val)
        {
            return static_cast<RigidbodyConstraints>(~static_cast<uint8_t>(val));
        }

        inline RigidbodyConstraints& operator|=(RigidbodyConstraints& lhs, RigidbodyConstraints rhs)
        {
            lhs = lhs | rhs;
            return lhs;
        }

        inline RigidbodyConstraints& operator&=(RigidbodyConstraints& lhs, RigidbodyConstraints rhs)
        {
            lhs = lhs & rhs;
            return lhs;
        }

        /// <summary>
        /// 指定したフラグが立っているか判定するヘルパー関数
        /// </summary>
        /// <param name="constraints">判定対象の制約</param>
        /// <param name="flag">判定するフラグ</param>
        /// <returns>フラグが立っている場合は true、それ以外は false</returns>
        [[nodiscard]] inline bool HasConstraint(RigidbodyConstraints constraints, RigidbodyConstraints flag)
        {
            return (constraints & flag) != RigidbodyConstraints::None;
        }

        /// <summary>
        /// 指定した軸方向の位置が凍結されているかどうかを判定するヘルパー関数
        /// </summary>
        /// <param name="constraints">判定する制約</param>
        /// <param name="axis">判定する軸方向のフラグ</param>
        /// <returns>凍結されている場合は true、それ以外の場合は false</returns>
        [[nodiscard]] inline bool IsFrozenPosition(RigidbodyConstraints constraints, RigidbodyConstraints axis)
        {
            return HasConstraint(constraints, axis);
        }

        /// <summary>
        /// 指定した軸方向の回転が凍結されているかどうかを判定するヘルパー関数
        /// </summary>
        /// <param name="constraints">判定する制約</param>
        /// <param name="axis">判定する軸方向のフラグ</param>
        /// <returns>凍結されている場合は true、それ以外の場合は false</returns>
        [[nodiscard]] inline bool IsFrozenRotation(RigidbodyConstraints constraints, RigidbodyConstraints axis)
        {
            return HasConstraint(constraints, axis);
        }
    }  // namespace Component
}  // namespace Game