#pragma once

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 太陽を表現するオブジェクト
        /// </summary>
        class SunLight : public GameObject
        {
            TYPE_INFO(SunLight, &GameObject::s_typeInfo);

        public:
            explicit SunLight(Core::Layer layer);

            void Initialize() override;
        };
    }  // namespace Object
}  // namespace Game