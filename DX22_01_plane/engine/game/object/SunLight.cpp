//インクルード=================================================
#include "SunLight.h"

#include "engine/game/component/DirectionalLight.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// レイヤーを設定
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        SunLight::SunLight(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// ライトコンポーネントの追加
        /// </summary>
        void SunLight::Initialize()
        {
            AddComponent<Component::DirectionalLight>();
        }
    }  // namespace Object
}  // namespace Game