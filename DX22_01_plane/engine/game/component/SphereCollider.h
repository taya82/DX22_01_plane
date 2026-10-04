#pragma once

#include <my/type_info.h>

#include "Collider.h"
#include "engine/common/TypeInfoMacro.h"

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
            SphereCollider(my::observer_ptr<Scene::GameScene> scene);

            void Initialize() override;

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

        private:
            float m_radius;  // 半径

        private:
            void CalulateShapeGeometry() override;
        };
    }  // namespace Component
}  // namespace Game