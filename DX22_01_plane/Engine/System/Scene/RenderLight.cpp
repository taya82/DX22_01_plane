//インクルード=================================================
#include "RenderLight.h"

#include "Renderer.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// 自身をレンダラーに登録する
        /// </summary>
        /// <param name="scene">登録先のシーン</param>
        RenderLight::RenderLight(my::observer_ptr<Scene> scene) :
            m_registeredScene(scene)
        {
            Register(m_registeredScene, *this);
        }

        /// <summary>
        /// 自身をレンダラーから登録解除する
        /// </summary>
        RenderLight::~RenderLight()
        {
            Unregister(m_registeredScene, *this);
        }
    }  // namespace Scene
}  // namespace System