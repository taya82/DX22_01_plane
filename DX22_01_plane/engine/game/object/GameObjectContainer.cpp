//インクルード=================================================
#include "GameObjectContainer.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 生存中のコンテナ一覧に自身を登録する
        /// </summary>
        GameObjectContainer::GameObjectContainer()
        {
            GetContainers().emplace_back(this);
        }

        /// <summary>
        /// 生存中のコンテナ一覧から自身を登録解除する
        /// </summary>
        GameObjectContainer::~GameObjectContainer()
        {
            Clear();
            std::erase(GetContainers(), this);
        }

        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void GameObjectContainer::Clear()
        {
            for (auto& objects : m_objects)
            {
                for (auto object : objects)
                {
                    object->DetachedFromScene();
                }
                objects.clear();
            }

            for (auto& objects : m_pendingObjects)
            {
                for (auto object : objects)
                {
                    object->DetachedFromScene();
                }
                objects.clear();
            }

            m_namedObjects.clear();
        }

        /// <summary>
        /// コンテナの更新
        /// </summary>
        void GameObjectContainer::Refresh()
        {
            // 生成予定のオブジェクトを追加
            for (size_t layer = 0; layer < LAYER_COUNT; ++layer)
            {
                auto& objects = m_objects[layer];
                auto& pending = m_pendingObjects[layer];

                for (auto object : pending)
                {
                    objects.emplace_back(object);
                    object->AddedToScene();
                }

                pending.clear();
            }
        }

        /// <summary>
        /// ゲームオブジェクトの参照を取り除く
        /// </summary>
        /// <param name="object">取り除くゲームオブジェクト</param>
        void GameObjectContainer::DetachGameObject(my::observer_ptr<GameObject> object)
        {
            if (!object)
            {
                return;
            }

            for (auto& objects : m_objects)
            {
                std::erase(objects, object);
            }

            for (auto& objects : m_pendingObjects)
            {
                std::erase(objects, object);
            }

            // 登録後にSetNameされていても、元の名前索引を解除する。
            const auto id = object->GetId();
            std::erase_if(m_namedObjects,
                          [id](const auto& item)
                          {
                              return item.second == id;
                          });

            object->DetachedFromScene();
        }

        /// <summary>
        /// 登録されている全てのゲームオブジェクトを一つの配列にまとめて取得するヘルパー関数
        /// </summary>
        /// <returns>登録されている全てのゲームオブジェクトのポインタの配列</returns>
        std::vector<my::observer_ptr<GameObject>> GameObjectContainer::CollectAllGameObjects() const
        {
            std::vector<my::observer_ptr<GameObject>> result;

            for (const auto& vec : m_objects)
            {
                for (auto obj : vec)
                {
                    if (obj && obj->IsExistence())
                    {
                        result.emplace_back(obj);
                    }
                }
            }

            return result;
        }

        /// <summary>
        /// 生存中の全コンテナからゲームオブジェクトを収集する
        /// </summary>
        /// <returns>検索対象となるゲームオブジェクトのポインタ配列</returns>
        std::vector<my::observer_ptr<GameObject>> GameObjectContainer::CollectGameObjectsFromAllContainers()
        {
            std::vector<my::observer_ptr<GameObject>> result;
            const auto& containers = GetContainers();

            // 後から登録されたコンテナを優先する。
            for (auto it = containers.rbegin(); it != containers.rend(); ++it)
            {
                if (!*it)
                {
                    continue;
                }

                auto objects = (*it)->CollectAllGameObjects();
                result.insert(result.end(), objects.begin(), objects.end());
            }

            return result;
        }

    }  // namespace Object
}  // namespace Game
