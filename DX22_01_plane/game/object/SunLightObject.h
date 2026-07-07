#pragma once

#include "GameObject.h"
#include "common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 太陽を表現するオブジェクト
        /// </summary>
        class SunLightObject : public GameObject
        {
            TYPE_INFO(SunLightObject, &GameObject::s_typeInfo);
        public:
            explicit SunLightObject(Core::Layer layer);

            void Initialize() override;
        };
    }  // namespace Object
}  // namespace Game