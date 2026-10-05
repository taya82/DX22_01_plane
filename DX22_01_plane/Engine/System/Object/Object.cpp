//インクルード=================================================
#include "Object.h"

#include "engine/system/scene/Scene.h"

namespace System
{
    namespace Object
    {
        /// <summary>
        /// シーンに登録するコンストラクタ。シーンが指定されていれば、登録を行う。
        /// </summary>
        /// <param name="scene"></param>
        Object::Object(my::observer_ptr<Scene::Scene> scene) :
            m_id(s_nextID.fetch_add(1)),
            m_name("Object_" + std::to_string(m_id))
        {
            if (scene)
            {
                AttachToScene(*scene);
            }
        }

        /// <summary>
        /// シーンからの登録解除を行う
        /// </summary>
        Object::~Object()
        {
            DetachFromScene();
        }

        /// <summary>
        /// 所属先を変更する
        /// </summary>
        /// <param name="scene">新しい所属先のシーン</param>
        void Object::AttachToScene(Scene::Scene& scene)
        {
            if (m_pScene == &scene)
            {
                return;
            }

            // 新しい一覧の確保に失敗した場合は、以前の所属を維持する。
            scene.Register(*this);
            DetachFromScene();
            m_pScene = &scene;
        }
        
        /// <summary>
        /// 所属先を解除する
        /// </summary>
        void Object::DetachFromScene()
        {
            if (m_pScene)
            {
                m_pScene->Unregister(*this);
                m_pScene.reset();
            }
        }
    }  // namespace Object
}  // namespace System