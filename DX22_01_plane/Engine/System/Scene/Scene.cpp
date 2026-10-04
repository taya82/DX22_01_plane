//インクルード=================================================
#include "Scene.h"

#include <algorithm>

#include "ISceneRender.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// 描画への参加者を登録する
        /// </summary>
        /// <param name="target">登録する描画参加者</param>
        void Scene::Register(ISceneRender& target)
        {
            if (std::find(m_renderObjects.begin(), m_renderObjects.end(), &target) == m_renderObjects.end())
            {
                m_renderObjects.emplace_back(&target);
            }
        }

        /// <summary>
        /// 描画への参加者の登録を解除する
        /// </summary>
        /// <param name="target">登録を解除する描画参加者</param>
        void Scene::Unregister(ISceneRender& target)
        {
            std::erase(m_renderObjects, &target);
        }

    }  // namespace Scene
}  // namespace System