#pragma once

#include "Collider.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/physics/PhysicsManager.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 半径と幅を持つ車輪形状の判定専用コンポーネント。衝突による押し返しは行わない。
        /// </summary>
        class WheelCollider : public Collider
        {
            TYPE_INFO(WheelCollider, &Collider::s_typeInfo);

        public:
            WheelCollider();

            void Initialize() override;

            // 自身の半径・幅・操舵角を使い、車体ローカルの指定位置から形状をスイープする。
            // minNormalDotで移動方向の逆向きと法線の内積を制限し、支持できない面を除外できる。
            [[nodiscard]] std::optional<System::Physics::SweepHit> Sweep(
                const DirectX::SimpleMath::Vector3& localCenter,
                const DirectX::SimpleMath::Vector3& worldDirection,
                float maxDistance,
                float minNormalDot = -1.0f) const;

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
