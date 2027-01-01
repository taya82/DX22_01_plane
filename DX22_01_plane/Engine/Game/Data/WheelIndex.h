#pragma once

#include <cstddef>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 車輪、サスペンション、描画ノードで共通の車輪インデックス
        /// </summary>
        namespace WheelIndex
        {
            inline constexpr std::size_t FRONT_RIGHT = 0;
            inline constexpr std::size_t REAR_RIGHT  = 1;
            inline constexpr std::size_t FRONT_LEFT  = 2;
            inline constexpr std::size_t REAR_LEFT   = 3;
            inline constexpr std::size_t COUNT       = 4;

            /// <summary>
            /// 指定した車輪が前輪かどうかを判定する。
            /// </summary>
            /// <param name="index">車輪のインデックス</param>
            /// <returns>前輪の場合はtrue</returns>
            [[nodiscard]] constexpr bool IsFrontWheel(std::size_t index)
            {
                return index == FRONT_RIGHT || index == FRONT_LEFT;
            }
        }  // namespace WheelIndex
    }  // namespace Data
}  // namespace Game
