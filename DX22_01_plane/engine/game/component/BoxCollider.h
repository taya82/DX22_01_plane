#pragma once

#include "Collider.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"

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
            BoxCollider(Game::Object::GameObject& owner);

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetSize() const -> Common::Math::Vector3
            {
                return m_size;
            }

            // --- セッター ---

            void SetSize(const Common::Math::Vector3& size)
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

        protected:
            void OnAwake() override;

        private:
            Common::Math::Vector3 m_size;  // 幅・高さ・奥行き

        private:
            void CalulateShapeGeometry() override;

#ifdef _DEBUG
            void DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const override;
#endif
        };
    }  // namespace Component
}  // namespace Game