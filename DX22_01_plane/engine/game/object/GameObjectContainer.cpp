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
            Containers().emplace_back(this);
        }

        /// <summary>
        /// 生存中のコンテナ一覧から自身を登録解除する
        /// </summary>
        GameObjectContainer::~GameObjectContainer()
        {
            std::erase(Containers(), this);
        }

        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void GameObjectContainer::Clear()
        {
            // 初回Refresh前の終了でも、生成待ちのコンポーネントを登録解除する。
            for (auto* arrays : {&m_objects, &m_pendingObjects})
            {
                for (auto& objects : *arrays)
                {
                    for (const auto& obj : objects)
                    {
                        if (obj)
                        {
                            obj->Deactivation();
                            obj->Finalize();
                        }
                    }
                    objects.clear();
                }
            }

            m_idSet.clear();
            m_nameSet.clear();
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

                for (auto& obj : pending)
                {
                    objects.emplace_back(std::move(obj));
                    objects.back()->AddedToScene();
                }

                pending.clear();
            }

            // オブジェクトの削除
            DeleteInvalidObjects();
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
                for (const auto& obj : vec)
                {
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
            const auto& containers = Containers();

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

        /// <summary>
        /// 生存中のコンテナ一覧を取得する内部関数
        /// </summary>
        std::vector<my::observer_ptr<GameObjectContainer>>& GameObjectContainer::Containers()
        {
            static std::vector<my::observer_ptr<GameObjectContainer>> s_containers;
            return s_containers;
        }

        /// <summary>
        /// 削除予約されたオブジェクトを削除する内部関数
        /// </summary>
        void GameObjectContainer::DeleteInvalidObjects()
        {
            for (auto& vec : m_objects)
            {
                std::erase_if(vec,
                              [&](const std::unique_ptr<GameObject>& obj)
                              {
                                  // 存在フラグが倒れていたら
                                  if (!obj || !obj->IsExistence())
                                  {
                                      if (obj)
                                      {
                                          m_idSet.erase(obj->GetId());
                                          m_nameSet.erase(obj->GetName());

                                          obj->Deactivation();
                                          obj->Finalize();
                                      }

                                      // 削除対象にする
                                      return true;
                                  }

                                  // 残す
                                  return false;
                              });
            }
        }
    }  // namespace Object
}  // namespace Game
