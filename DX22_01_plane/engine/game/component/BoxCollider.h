#pragma once

#include "Collider.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// Boxの当たり判定を表すコンポーネント
        /// </summary>
        class BoxCollider : public Collider
        {
            TYPE_INFO(BoxCollider, &Collider::s_typeInfo);

        private:
            DirectX::SimpleMath::Vector3 m_size;  // 幅・高さ・奥行き

        public:
            BoxCollider();

            void Initialize() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto size() const -> DirectX::SimpleMath::Vector3
            {
                return m_size;
            }

            // --- セッター ---

            void SetSize(const DirectX::SimpleMath::Vector3& size) ;
        };
    }  // namespace Component
}  // namespace Game