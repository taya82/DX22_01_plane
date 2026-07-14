//インクルード=================================================
#include "DefaultCamera.h"

#include "engine/game/component/PerspectiveCamera.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// レイヤーを設定
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        DefaultCamera::DefaultCamera(Core::Layer layer) :
            GameObject(layer)
        {}

        /// <summary>
        /// カメラコンポーネントの追加
        /// </summary>
        void DefaultCamera::Initialize()
        {
            GameObject::Initialize();

            AddComponent<Component::PerspectiveCamera>();
        }
    }  // namespace Object
}  // namespace Game