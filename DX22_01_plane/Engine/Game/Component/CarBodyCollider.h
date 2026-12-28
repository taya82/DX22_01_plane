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
            explicit CarBodyCollider(Game::Object::GameObject& owner);

        protected:
            void OnAwake() override;

        private:
            void CalulateShapeGeometry() override;
        };
    }  // namespace Component
}  // namespace Game
