#pragma once

#include <DirectXCollision.h>
#include <SimpleMath.h>

namespace Game
{
    namespace Math
    {
        /// <summary>
        /// 軸に平行な境界箱を表現する構造体
        /// </summary>
        struct Bounds
        {
            DirectX::SimpleMath::Vector3 center;   // 中心座標
            DirectX::SimpleMath::Vector3 extents;  // 中心からの広がり（各軸のサイズの半分）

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
            Bounds(const DirectX::SimpleMath::Vector3& c, const DirectX::SimpleMath::Vector3& e) :
                center(c),
                extents(e)
            {}

            /// <summary>
            /// BoundingBox に変換する
            /// </summary>
            /// <returns>変換されたボックス</returns>
            DirectX::BoundingBox ToBoundingBox() const
            {
                return DirectX::BoundingBox(center, extents);
            }

            /// <summary>
            /// 他の Bounds と交差しているかどうかを判定する
            /// </summary>
            /// <param name="other">判定対象の Bounds</param>
            /// <returns>交差しているかどうか</returns>
            bool Intersects(const Bounds& other) const
            {
                return ToBoundingBox().Intersects(other);
            }

            /// <summary>
            /// 指定した点が Bounds の中にあるかどうかを判定する
            /// </summary>
            /// <param name="point">判定対象の点</param>
            /// <returns>中にあるかどうか</returns>
            bool Contains(const DirectX::SimpleMath::Vector3& point) const
            {
                return ToBoundingBox().Contains(point) != DirectX::DISJOINT;
            }

            /// <summary>
            /// <para>BoundingBox への暗黙の変換演算子</para>
            /// <para>DirectX::BoundingBoxと同じ構造を持っているため暗黙の変換を許可する</para>
            /// </summary>
            /// <returns>変換された BoundingBox</returns>
            operator DirectX::BoundingBox() const
            {
                return ToBoundingBox();
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetSize() const -> DirectX::SimpleMath::Vector3
            {
                return extents * 2.0f;
            }

            [[nodiscard]] auto GetMin() const -> DirectX::SimpleMath::Vector3
            {
                return center - extents;
            }

            [[nodiscard]] auto GetMax() const -> DirectX::SimpleMath::Vector3
            {
                return center + extents;
            }
        };
    }  // namespace Math
}  // namespace Game