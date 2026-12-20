//インクルード=================================================
#include "Renderable.h"

#include "Renderer.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// 自身をレンダラーに登録する
        /// </summary>
        /// <param name="scene">登録先のシーン</param>
        Renderable::Renderable(my::observer_ptr<Scene> scene) :
            m_registeredScene(scene)
        {
            Register(m_registeredScene, *this);
        }

        /// <summary>
        /// 自身をレンダラーから登録解除する
        /// </summary>
        Renderable::~Renderable()
        {
            Unregister(m_registeredScene, *this);
        }
    }  // namespace Scene
}  // namespace System