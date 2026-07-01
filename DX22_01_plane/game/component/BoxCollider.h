#pragma once

#include <my/type_info.h>

#include "Collider.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// Boxの当たり判定を表すコンポーネント
        /// </summary>
        class BoxCollider : public Collider
        {
        private:
            DirectX::SimpleMath::Vector3 m_size;  // 幅・高さ・奥行き

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Collider::s_typeInfo};

        public:
            BoxCollider();

            void Initialize() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return BoxCollider::s_typeInfo;
            }

            [[nodiscard]] auto size() const -> DirectX::SimpleMath::Vector3
            {
                return m_size;
            }

            // --- セッター ---

            void SetSize(const DirectX::SimpleMath::Vector3& size) ;
        };
    }  // namespace Component
}  // namespace Game