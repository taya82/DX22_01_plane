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
        UICamera::UICamera(Core::Layer layer) :
            GameObject(layer)
        {}

        /// <summary>
        /// カメラコンポーネントの追加
        /// </summary>
        void UICamera::Initialize()
        {
            GameObject::Initialize();

            AddComponent<Component::OrthographicCamera>();
        }
    }  // namespace Object
}  // namespace Game