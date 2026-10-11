//インクルード=================================================
#include "GameObjectContainer.h"

#include <algorithm>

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
            std::erase(GetContainers(), this);
        }

        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void GameObjectContainer::Clear()
        {
            for (auto& objects : m_objects)
            {
                objects.clear();
            }
            for (auto& objects : m_pendingObjects)
            {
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

                std::erase_if(objects,
                              [](auto id)
                              {
                                  return !GameObject::FindByID(id);
                              });

                for (auto id : pending)
                {
                    if (auto object = GameObject::FindByID<GameObject>(id))
                    {
                        objects.push_back(id);
                        object->AddedToScene();
                    }
                }

                pending.clear();
            }

            std::erase_if(m_namedObjects,
                          [](const auto& item)
                          {
                              return !GameObject::FindByID(item.second);
                          });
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
                for (auto id : vec)
                {
                    auto obj = GameObject::FindByID<GameObject>(id);
                    if (obj && obj->IsExistence())
                    {
                        result.emplace_back(obj.get());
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
