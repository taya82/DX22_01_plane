#pragma once

#include <my/type_info.h>

#include "Collider.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// Sphereの当たり判定を表すコンポーネント
        /// </summary>
        class SphereCollider : public Collider
        {
        private:
            float m_radius;  // 半径

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Collider::s_typeInfo};

        public:
            SphereCollider();

            void Initialize() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return SphereCollider::s_typeInfo;
            }

            [[nodiscard]] auto radius() const -> float
            {
                return m_radius;
            }

            // --- セッター ---

            void SetRadius(float radius);
        };
    }  // namespace Component
}  // namespace Game