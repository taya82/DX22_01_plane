//インクルード=================================================
#include "GameObjectContainer.h"

#include "System/Debug/DebugLogger.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void GameObjectContainer::Clear()
        {
            for (auto& vec : m_objects)
            {
                for (const auto& obj : vec)
                {
                    if (obj)
                    {
                        // ゲームオブジェクトの終了処理
                        obj->Finalize();
                    }
                }

                vec.clear();
            }

            m_idTable.clear();
            m_nameTable.clear();
            m_delayCreates.clear();
        }

        /// <summary>
        /// コンテナの更新
        /// </summary>
        void GameObjectContainer::Refresh()
        {
            // 一度ムーブする
            auto currentCreates = std::move(m_delayCreates);

            // 新規オブジェクトを一括生成
            for (const auto& create : currentCreates)
            {
                create();
            }

            // オブジェクトの削除
            DeleteInvalidObjects();
        }

        /// <summary>
        /// オブジェクトのIDを名前で検索
        /// </summary>
        /// <param name="name">検索したいオブジェクトの名前</param>
        /// <returns>
        /// <para>該当する名前のオブジェクトが存在すればそのID</para>
        /// <para>なければINVALID_IDを返す</para>
        /// </returns>
        GameObject::ID GameObjectContainer::FindIDByName(const GameObject::Name& name) const
        {
            auto it = m_nameTable.find(name);

            // 該当する名前のオブジェクトがなければINVALID_IDを返す
            if (it == m_nameTable.end())
            {
                return GameObject::INVALID_ID;
            }

            return it->second;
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
                                          m_idTable.erase(obj->id());
                                          m_nameTable.erase(obj->name());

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