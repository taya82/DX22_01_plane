#pragma once

#include <cmath>
#include <memory>

#include "Collider.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 車輪のRigidbodyに付ける、半径と幅を持つ円柱形状のコライダー。
        /// </summary>
        class WheelCollider : public Collider
        {
            TYPE_INFO(WheelCollider, &Collider::s_typeInfo);

        public:
            WheelCollider();
            ~WheelCollider() override;

            void Initialize() override;
            void Finalize() override;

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
            // PhysXの円柱コールバックはcppへ隠し、シェイプが参照する間は保持する。
            struct CylinderData;
            std::unique_ptr<CylinderData> m_cylinderData;

            float m_radius;  // 車輪の半径（ローカルYZ平面）
            float m_width;   // 車輪の全幅（ローカルX軸方向）

        private:
            void CalulateShapeGeometry() override;
        };
    }  // namespace Component
}  // namespace Game
