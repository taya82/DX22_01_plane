//インクルード=================================================
#include "Scene.h"

#include <algorithm>
#include <cassert>

#include "engine/system/object/Object.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// オブジェクトの確認
        /// </summary>
        Scene::~Scene()
        {
            // 所属ObjectはSceneより先に破棄、または登録解除する。
            assert(m_objects.empty() && "Objects must be detached before their scene is destroyed");
        }

        /// <summary>
        /// オブジェクトをシーンに登録する
        /// </summary>
        /// <param name="target">登録するオブジェクト</param>
        void Scene::Register(Object::Object& target)
        {
            if (std::find(m_objects.begin(), m_objects.end(), &target) == m_objects.end())
            {
                m_objects.emplace_back(&target);
            }
        }

        /// <summary>
        /// オブジェクトをシーンから登録解除する
        /// </summary>
        /// <param name="target">登録解除するオブジェクト</param>
        void Scene::Unregister(Object::Object& target)
        {
            std::erase(m_objects, &target);
        }
    }  // namespace Scene
}  // namespace System