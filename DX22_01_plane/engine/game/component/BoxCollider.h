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

        public:
            BoxCollider(my::observer_ptr<Scene::GameScene> scene);

            void Initialize() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetSize() const -> DirectX::SimpleMath::Vector3
            {
                return m_size;
            }

            // --- セッター ---

            void SetSize(const DirectX::SimpleMath::Vector3& size)
            {
                if (TryUpdateDimension(m_size, size))
                {
                    CalulateShapeGeometry();
                }
            }

            void SetSize(float size)
            {
                if (TryUpdateDimension(m_size, {size, size, size}))
                {
                    CalulateShapeGeometry();
                }
            }

        private:
            DirectX::SimpleMath::Vector3 m_size;  // 幅・高さ・奥行き

        private:
            void CalulateShapeGeometry() override;
        };
    }  // namespace Component
}  // namespace Game