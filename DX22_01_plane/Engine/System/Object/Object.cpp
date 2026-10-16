//インクルード=================================================
#include "Object.h"

#include "ObjectStorage.h"
#include "engine/system/debug/Logger.h"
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
            m_name("Object_" + std::to_string(m_id)),
            m_isPendingDestroy(false)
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
        /// オブジェクトの初期化処理を実行する
        /// </summary>
        void Object::Initialize()
        {
            OnAwake();
        }

        /// <summary>
        /// オブジェクトの破棄処理を実行する
        /// </summary>
        void Object::Finalize()
        {
            OnDestroy();
        }

        /// <summary>
        /// オブジェクトの破棄を予約する。実際の削除は更新終了時に行われる。
        /// </summary>
        /// <param name="target">破棄するオブジェクト</param>
        void Object::Destroy(my::observer_ptr<Object> target)
        {
            if (!target || target->m_isPendingDestroy)
            {
                return;
            }
            if (!target->m_pScene || ObjectStorage::Find(target->m_id) != target)
            {
                Debug::Logger::Error("Destroy requires a scene and ObjectStorage ownership");
                return;
            }

            target->m_pScene->ReserveDestroy(target->m_id);
            target->m_isPendingDestroy = true;
        }

        /// <summary>
        /// 終了処理内で関連オブジェクトを即時破棄する
        /// </summary>
        /// <param name="target">破棄するオブジェクト</param>
        void Object::DestroyNow(my::observer_ptr<Object> target)
        {
            if (!target)
            {
                return;
            }
            if (ObjectStorage::Find(target->GetId()) != target)
            {
                Debug::Logger::Error("DestroyNow requires ObjectStorage ownership");
                return;
            }

            target->m_isPendingDestroy = true;
            ObjectStorage::Destroy(target->GetId());
        }

        /// <summary>
        /// 所属先を変更する内部関数
        /// </summary>
        /// <param name="scene">新しい所属先のシーン</param>
        void Object::AttachToScene(Scene::Scene& scene)
        {
            if (m_pScene == &scene)
            {
                return;
            }

            // 新しい一覧の確保に失敗した場合は、以前の所属を維持する。
            if (m_isPendingDestroy || ObjectStorage::Find(m_id))
            {
                Debug::Logger::Error("Cannot move a stored object to another scene");
                return;
            }

            if (!scene.Register(*this))
            {
                return;
            }
            DetachFromScene();
            m_pScene = &scene;
        }

        /// <summary>
        /// 所属先を解除する内部関数
        /// </summary>
        void Object::DetachFromScene()
        {
            if (m_pScene)
            {
                m_pScene->Unregister(*this);
                m_pScene.reset();
            }
        }

        /// <summary>
        /// Objectを生成し、所有権をStorageに登録する内部関数
        /// </summary>
        /// <param name="factory">オブジェクトの生成処理</param>
        /// <returns>生成したオブジェクトのポインタ</returns>
        my::observer_ptr<Object> Object::InstantiateObject(const std::function<std::unique_ptr<Object>()>& factory)
        {
            return ObjectStorage::Create(factory);
        }

        /// <summary>
        /// 指定されたIDのオブジェクトを検索する内部関数
        /// </summary>
        /// <param name="id">検索するオブジェクトのID</param>
        /// <returns>見つかったオブジェクトのポインタ、見つからなかった場合はnullptr</returns>
        my::observer_ptr<Object> Object::FindObjectByID(ID id)
        {
            return ObjectStorage::Find(id);
        }
    }  // namespace Object
}  // namespace System
