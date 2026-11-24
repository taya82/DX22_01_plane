//インクルード=================================================
#include "RenderCamera.h"

#include "Renderer.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// 自身をレンダラーに登録する
        /// </summary>
        /// <param name="scene">登録先のシーン</param>
        RenderCamera::RenderCamera(my::observer_ptr<Scene> scene) :
            m_registeredScene(scene),
            m_radialBlurWidth(0.0f)
        {
            Register(m_registeredScene, *this);
        }

        /// <summary>
        /// 自身をレンダラーから登録解除する
        /// </summary>
        RenderCamera::~RenderCamera()
        {
            Unregister(m_registeredScene, *this);
        }
    }  // namespace Scene
}  // namespace System