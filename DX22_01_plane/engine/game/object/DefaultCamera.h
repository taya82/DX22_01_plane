#pragma once

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// デフォルトカメラ
        /// </summary>
        class DefaultCamera : public GameObject
        {
            TYPE_INFO(DefaultCamera, &GameObject::s_typeInfo);

        public:
            explicit DefaultCamera(Core::Layer layer);

            void Initialize() override;
        };
    }  // namespace Object
}  // namespace Game