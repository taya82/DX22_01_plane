#pragma once

#include "Collider.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 前後の下端を斜めに切り落とした車体用の凸メッシュコライダー
        /// </summary>
        class CarBodyCollider : public Collider
        {
            TYPE_INFO(CarBodyCollider, &Collider::s_typeInfo);

        public:
            // 車体の当たり判定と復帰地点の検索に共通の寸法 [m]
            static constexpr float HALF_WIDTH  = 2.0f;
            static constexpr float HALF_LENGTH = 4.25f;

            explicit CarBodyCollider(Game::Object::GameObject& owner);

        protected:
            void OnAwake() override;

        private:
            void CalulateShapeGeometry() override;

#ifdef _DEBUG
            void DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const override;
#endif
        };
    }  // namespace Component
}  // namespace Game
