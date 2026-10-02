//インクルード=================================================
#include "UICamera.h"

#include "engine/game/component/OrthographicCamera.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// レイヤーを設定
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        UICamera::UICamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// カメラコンポーネントの追加
        /// </summary>
        void UICamera::Initialize()
        {
            GameObject::Initialize();

            auto camera = AddComponent<Component::OrthographicCamera>();
            camera->RegisterTargetLayers({Core::Layer::UI});
        }
    }  // namespace Object
}  // namespace Game
