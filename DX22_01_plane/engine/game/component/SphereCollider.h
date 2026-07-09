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

        private:
            float m_radius;  // 半径

        public:
            SphereCollider();

            void Initialize() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto radius() const -> float
            {
                return m_radius;
            }

            // --- セッター ---

            void SetRadius(float radius);
        };
    }  // namespace Component
}  // namespace Game