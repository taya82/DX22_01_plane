#pragma once

#include <cmath>

#include "Collider.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/System/Physics/PhysicsManager.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 車体に付ける接地検索専用の近似円柱（32角柱の凸メッシュ）。
        /// 通常の衝突反応は行わず、Sweep結果をサスペンションへ渡す。
        /// </summary>
        class WheelCollider : public Collider
        {
            TYPE_INFO(WheelCollider, &Collider::s_typeInfo);

        public:
            WheelCollider(Game::Object::GameObject& owner);

            void ApplySteeringAngle(float radians);

            // 取付位置から車体の下方向へ円柱を移動し、路面を探す。
            [[nodiscard]] std::optional<System::Physics::SweepHit> SweepGround(const DirectX::SimpleMath::Vector3& localAnchor,
                                                                               float restLength) const;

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

            [[nodiscard]] auto GetLocalMatrix() const -> DirectX::SimpleMath::Matrix
            {
                return CalculateLocalMatrix();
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

        protected:
            void OnAwake() override;

        private:
            float m_radius;  // 車輪の半径（ローカルYZ平面）
            float m_width;   // 車輪の全幅（ローカルX軸方向）

        private:
            void CalulateShapeGeometry() override;
            [[nodiscard]] DirectX::SimpleMath::Matrix CalculateLocalMatrix() const;

#ifdef _DEBUG
            void DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const override;
#endif
        };
    }  // namespace Component
}  // namespace Game
