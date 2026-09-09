#pragma once

#include "Collider.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 半径と幅を持つ車輪形状の当たり判定を表すコンポーネント
        /// </summary>
        class WheelCollider : public Collider
        {
            TYPE_INFO(WheelCollider, &Collider::s_typeInfo);

        public:
            WheelCollider();

            void Initialize() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetRadius() const -> float
            {
                return m_radius;
            }

            [[nodiscard]] auto GetWidth() const -> float
            {
                return m_width;
            }

            // --- セッター ---

            void SetWidth(float width)
            {
                if (TryUpdateDimension(m_width, width))
                {
                    CalulateShapeGeometry();
                }
            }

            void SetRadius(float radius)
            {
                if (TryUpdateDimension(m_radius, radius))
                {
                    CalulateShapeGeometry();
                }
            }

        private:
            float m_radius;  // 車輪の半径（ローカルYZ平面）
            float m_width;   // 車輪の全幅（ローカルX軸方向）

        private:
            void CalulateShapeGeometry() override;
        };
    }  // namespace Component
}  // namespace Game
