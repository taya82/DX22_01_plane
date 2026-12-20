#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "Engine/Common/TypeInfoMacro.h"
#include "ModelObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 地形を描画するゲームオブジェクト
        /// </summary>
        class Ground : public ModelObject
        {
            TYPE_INFO(Ground, &ModelObject::s_typeInfo);

        public:
            Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

        protected:
            void OnAwake() override;
            [[nodiscard]] my::observer_ptr<Component::MeshRenderer> AddModelRenderer() override;
        };
    }  // namespace Object
}  // namespace Game
