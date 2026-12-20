//インクルード=================================================
#include "Scene.h"

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

#include "Engine/System/Debug/Logger.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="name">シーンの名前</param>
        Scene::Scene(std::string_view name) :
            m_name(name),
            m_isClosing(false)
        {}

        /// <summary>
        /// オブジェクトの確認とデバック関数の登録解除
        /// </summary>
        Scene::~Scene()
        {
            Close();
            // 所属ObjectはSceneより先に破棄、または登録解除する。
            assert(m_objectsByID.empty() && "Objects must be detached before their scene is destroyed");
        }

        /// <summary>
        /// オブジェクトをシーンに登録する
        /// </summary>
        /// <param name="target">登録するオブジェクト</param>
        /// <returns>登録可能ならtrue、終了中ならfalse</returns>
        bool Scene::Register(Object::Object& target)
        {
            if (m_isClosing)
            {
                Debug::Logger::Error("Cannot register an object in a closing scene");
                return false;
            }

            m_objectsByID.emplace(target.GetId(), &target);

            return true;
        }

        /// <summary>
        /// オブジェクトをシーンから登録解除する
        /// </summary>
        /// <param name="target">登録解除するオブジェクト</param>
        void Scene::Unregister(Object::Object& target)
        {
            m_objectsByID.erase(target.GetId());
        }

        /// <summary>
        /// 生成待ちを含む所属オブジェクトを破棄する
        /// </summary>
        void Scene::Close()
        {
            if (m_isClosing)
            {
                return;
            }

            m_isClosing = true;

            // 一覧は破棄に伴い更新されるため、先に全対象の破棄を予約する。
            for (const auto& [id, object] : m_objectsByID)
            {
                Object::Object::Destroy(object);
            }

            ProcessPendingDestroy();
            m_pendingDestroy.clear();
        }

        /// <summary>
        /// オブジェクトの破棄を予約する
        /// </summary>
        /// <param name="id">破棄するオブジェクトのID</param>
        void Scene::ReserveDestroy(Object::Object::ID id)
        {
            m_pendingDestroy.emplace_back(id);
        }

        /// <summary>
        /// 予約されたオブジェクトの破棄を処理する
        /// </summary>
        void Scene::ProcessPendingDestroy()
        {
            // 終了処理中の追加予約は次回へ回す
            std::vector<Object::Object::ID> ids(m_pendingDestroy.begin(), m_pendingDestroy.end());
            m_pendingDestroy.clear();

            // 生成順に処理し、同じバッチの所有者をComponentより先に破棄する。
            std::sort(ids.begin(), ids.end());
            for (auto id : ids)
            {
                auto object = Object::Object::FindByID(id);
                if (!object || !object->IsPendingDestroy())
                {
                    continue;
                }

                Object::Object::DestroyNow(object);
            }
        }

        /// <summary>
        /// 非同期のロード処理
        /// </summary>
        bool Scene::LoadAsync()
        {
            return OnLoadAsync();
        }
    }  // namespace Scene
}  // namespace System
