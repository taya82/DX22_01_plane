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
        SunLight::SunLight(Core::Layer layer) :
            GameObject(layer)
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