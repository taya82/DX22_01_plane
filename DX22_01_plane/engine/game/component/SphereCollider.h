#pragma once

#include <my/type_info.h>

#include "Collider.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// Sphereの当たり判定を表すコンポーネント
        /// </summary>
        class SphereCollider : public Collider
        {
            TYPE_INFO(SphereCollider, &Collider::s_typeInfo);

        public:
            SphereCollider(Game::Object::GameObject& owner);

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetRadius() const -> float
            {
                return m_radius;
            }

            // --- セッター ---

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
            float m_radius;  // 半径

        private:
            void CalulateShapeGeometry() override;

#ifdef _DEBUG
            void DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const override;
#endif
        };
    }  // namespace Component
}  // namespace Game