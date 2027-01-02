#pragma once

#include <DirectXCollision.h>

#include "MathTypes.h"

namespace Common
{
    namespace Math
    {
        /// <summary>
        /// 軸に平行な境界箱を表現する構造体
        /// </summary>
        struct Bounds
        {
            Vector3 center;   // 中心座標
            Vector3 extents;  // 中心からの広がり（各軸のサイズの半分）

            /// <summary>
            /// メンバ変数の初期化
            /// </summary>
            Bounds() :
                center(0.0f, 0.0f, 0.0f),
                extents(0.0f, 0.0f, 0.0f)
            {}

            /// <summary>
            /// 値を指定するコンストラクタ
            /// </summary>
            /// <param name="c">中心座標</param>
            /// <param name="e">サイズの半分</param>
            Bounds(const Vector3& c, const Vector3& e) :
                center(c),
                extents(e)
            {}

            /// <summary>
            /// BoundingBox に変換する
            /// </summary>
            /// <returns>変換されたボックス</returns>
            [[nodiscard]] DirectX::BoundingBox ToBoundingBox() const
            {
                return DirectX::BoundingBox(center, extents);
            }

            /// <summary>
            /// 行列で変換した境界箱を囲む、座標軸に平行な境界箱を返す
            /// </summary>
            /// <param name="matrix">変換行列</param>
            /// <returns>変換先の座標系での境界箱</returns>
            [[nodiscard]] Bounds Transform(const Matrix& matrix) const
            {
                DirectX::BoundingBox transformed;
                ToBoundingBox().Transform(transformed, matrix);
                return Bounds(transformed.Center, transformed.Extents);
            }

            /// <summary>
            /// 他の Bounds と交差しているかどうかを判定する
            /// </summary>
            /// <param name="other">判定対象の Bounds</param>
            /// <returns>交差しているかどうか</returns>
            [[nodiscard]] bool Intersects(const Bounds& other) const
            {
                return ToBoundingBox().Intersects(other.ToBoundingBox());
            }

            /// <summary>
            /// 指定した点が Bounds の中にあるかどうかを判定する
            /// </summary>
            /// <param name="point">判定対象の点</param>
            /// <returns>中にあるかどうか</returns>
            [[nodiscard]] bool Contains(const Vector3& point) const
            {
                return ToBoundingBox().Contains(point) != DirectX::DISJOINT;
            }

            /// <summary>
            /// DirectX::BoundingBox に暗黙変換する
            /// </summary>
            /// <returns>変換された BoundingBox</returns>
            operator DirectX::BoundingBox() const
            {
                return ToBoundingBox();
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetSize() const -> Vector3
            {
                return extents * 2.0f;
            }

            [[nodiscard]] auto GetMin() const -> Vector3
            {
                return center - extents;
            }

            [[nodiscard]] auto GetMax() const -> Vector3
            {
                return center + extents;
            }
        };
    }  // namespace Math
}  // namespace Common
