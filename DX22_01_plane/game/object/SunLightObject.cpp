//インクルード=================================================
#include "SunLightObject.h"

#include "game/component/DirectionalLight.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// レイヤーを設定
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        SunLightObject::SunLightObject(Core::Layer layer) :
            GameObject(layer)
        {}

        /// <summary>
        /// ライトコンポーネントの追加
        /// </summary>
        void SunLightObject::Initialize()
        {
            AddComponent<Component::DirectionalLight>();
        }
    }  // namespace Object
}  // namespace Game