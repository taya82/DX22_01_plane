#pragma once

#include <array>
#include <cassert>
#include <functional>
#include <future>
#include <memory>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "GameObject.h"
#include "common/NonCopyable.h"
#include "game/core/Layer.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// <para>ゲームオブジェクトを格納するクラス</para>
        /// <para>このクラスはゲームオブジェクトを格納するだけで、具体的な処理は行わない</para>
        /// <para>ゲームオブジェクトを使用する側がこのクラスからゲームオブジェクトを取得する</para>
        /// </summary>
        class GameObjectContainer : private Common::NonCopyable
        {
        public:
            static constexpr size_t LAYER_COUNT = static_cast<size_t>(Core::Layer::LAYER_MAX);

            using ObjectArrays = std::array<std::vector<std::unique_ptr<GameObject>>, LAYER_COUNT>;
            using IDTable      = std::unordered_map<GameObject::ID, my::observer_ptr<GameObject>>;
            using NameTable    = std::unordered_map<GameObject::Name, GameObject::ID>;

        private:
            // 生成したオブジェクトをレイヤーごとに格納する配列
            ObjectArrays m_objects;

            // IDテーブル
            IDTable m_idTable;
            // 名前テーブル
            NameTable m_nameTable;

            // 遅延生成リスト
            std::vector<std::function<void()>> m_delayCreates;

        private:
            // 無効なオブジェクトを削除する
            void DeleteInvalidObjects();

        public:
            void Refresh();
            void Clear();

        public:
            // --- 登録系メソッド ---

            /// <summary>
            /// <para>オブジェクトの登録</para>
            /// <para>呼び出し元で必ず明示的に初期化すること（AddGameObject内では呼ばない）</para>
            /// </summary>
            /// <typeparam name="T">登録するオブジェクトの型</typeparam>
            /// <typeparam name="Args">コンストラクタに渡す引数の型</typeparam>
            /// <param name="name">登録するオブジェクトの名前</param>
            /// <param name="layer">登録するオブジェクトのレイヤー</param>
            /// <param name="args">コンストラクタに渡す引数（可変長）</param>
            /// <returns>
            /// <para>登録に成功した場合はオブジェクトのポインタ</para>
            /// <para>失敗した場合はnullptrを返す</para>
            /// </returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] my::observer_ptr<T> AddGameObject(const GameObject::Name& name,
                                                            Core::Layer layer,
                                                            Args&&... args)
            {
                // オブジェクト生成（完全転送）
                auto obj = std::make_unique<T>(layer, std::forward<Args>(args)...);
                my::observer_ptr<T> obsPtr(obj);

                // オブジェクトのIDを取得
                GameObject::ID id = obsPtr->id();

                // 無効なIDまたは既に同じIDが登録されている場合はnullptrを返す
                if (id == GameObject::INVALID_ID || m_idTable.contains(id))
                {
                    return nullptr;
                }

                // 名前が空でない場合は名前を登録
                if (!name.empty())
                {
                    // 同じ名前のオブジェクトが既に存在する場合はnullptrを返す
                    if (m_nameTable.contains(name))
                    {
                        return nullptr;
                    }

                    // 名前を登録してオブジェクトに名前をセット
                    m_nameTable.emplace(name, id);
                    obsPtr->SetName(name);
                }

                // IDを登録
                m_idTable.emplace(id, obsPtr);

                // レイヤーを元に配列に格納
                auto index = static_cast<size_t>(obsPtr->layer());
                m_objects[index].emplace_back(std::move(obj));

                return obsPtr;
            }

            /// <summary>
            /// <para>オブジェクトを遅延登録</para>
            /// <para>呼び出し元で必ずstd::futureからポインタを取得し明示的に初期化すること（AddGameObject内では呼ばない）</para>
            /// </summary>
            /// <typeparam name="T">登録するオブジェクトの型</typeparam>
            /// <typeparam name="Args">コンストラクタに渡す引数の型</typeparam>
            /// <param name="name">登録するオブジェクトの名前</param>
            /// <param name="layer">登録するオブジェクトのレイヤー</param>
            /// <param name="args">コンストラクタに渡す引数（可変長）</param>
            /// <returns>Refresh()後にポインタを取得できるstd::future</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] std::future<my::observer_ptr<T>> RequestAddGameObject(const GameObject::Name& name,
                                                                                Core::Layer layer,
                                                                                Args&&... args)
            {
                auto promise                            = std::make_shared<std::promise<my::observer_ptr<T>>>();
                std::future<my::observer_ptr<T>> future = promise->get_future();

                m_delayCreates.emplace_back(
                    [this, promise, name, layer, ... args = std::forward<Args>(args)]() mutable
                    {
                        my::observer_ptr<T> result = this->AddGameObject<T>(name, layer, std::move(args)...);
                        promise->set_value(result);
                    });

                return future;
            }

        public:
            // --- 検索系メソッド ---

            /// <summary>
            /// 条件を満たす最初のオブジェクトを取得します。
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="predicate">検索条件のラムダ（省略で型一致のみ）</param>
            /// <returns>
            /// <para>該当するオブジェクトのポインタ</para>
            /// <para>存在しなければ nullptr を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] my::observer_ptr<T> FindGameObject(
                std::function<bool(my::observer_ptr<T>)> predicate = nullptr) const
            {
                // 取得したい型の情報を取得
                const my::type_info& targetTypeInfo = T::s_typeInfo;

                for (const auto& vec : m_objects)
                {
                    for (const auto& obj : vec)
                    {
                        if (!obj || !obj->IsExistence())
                        {
                            continue;
                        }

                        // 型情報をチェック
                        if (obj->typeInfo().is_derived_from(targetTypeInfo))
                        {
                            my::observer_ptr<T> casted = static_cast<T*>(obj.get());

                            if (!predicate || predicate(casted))
                            {
                                return casted;
                            }
                        }
                    }
                }

                return nullptr;
            }

            /// <summary>
            /// 条件を満たす全てのオブジェクトを取得します。
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="predicate">検索条件のラムダ（省略で型一致のみ）</param>
            /// <returns>
            /// <para>該当するオブジェクトのポインタの配列</para>
            /// <para>存在しなければ空の配列を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] std::vector<my::observer_ptr<T>> FindGameObjects(
                std::function<bool(my::observer_ptr<T>)> predicate = nullptr) const
            {
                std::vector<my::observer_ptr<T>> result;

                // 取得したい型の情報を取得
                const my::type_info& targetTypeInfo = T::s_typeInfo;

                for (const auto& vec : m_objects)
                {
                    for (const auto& obj : vec)
                    {
                        if (!obj || !obj->IsExistence())
                        {
                            continue;
                        }

                        // 型情報をチェック
                        if (obj->typeInfo().is_derived_from(targetTypeInfo))
                        {
                            my::observer_ptr<T> casted = static_cast<T*>(obj.get());

                            if (!predicate || predicate(casted))
                            {
                                result.emplace_back(casted);
                            }
                        }
                    }
                }

                return result;
            }

            /// <summary>
            /// 指定されたIDに対応するオブジェクトを取得します。
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="id">検索するオブジェクトのID</param>
            /// <returns>
            /// <para>該当するIDのオブジェクトのポインタ</para>
            /// <para>存在しなければ nullptr を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] my::observer_ptr<T> FindGameObjectByID(GameObject::ID id) const
            {
                auto it = m_idTable.find(id);

                // 該当するIDのオブジェクトがなければnullptrを返す
                if (it == m_idTable.end())
                {
                    return nullptr;
                }

                my::observer_ptr<GameObject> obj = it->second;
                if (!obj || !obj->IsExistence())
                {
                    return nullptr;
                }

                // 型チェック
                if (!obj->typeInfo().is_derived_from(T::s_typeInfo))
                {
                    return nullptr;
                }

                my::observer_ptr<T> casted = static_cast<T*>(obj.get());
                return casted;
            }

            /// <summary>
            /// 指定された名前に対応するオブジェクトを取得します。
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="name">検索するオブジェクトの名前</param>
            /// <returns>
            /// <para>該当する名前のオブジェクトのポインタ</para>
            /// <para>存在しなければ nullptr を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] my::observer_ptr<T> FindGameObjectByName(const GameObject::Name& name) const
            {
                return FindGameObjectByID<T>(FindIDByName(name));
            }

            // オブジェクトのIDを名前で検索
            [[nodiscard]] auto FindIDByName(const GameObject::Name& name) const -> GameObject::ID;

            // 登録されている全てのゲームオブジェクトを一つの配列にまとめて取得するヘルパー関数
            [[nodiscard]] auto CollectAllGameObjects() const -> std::vector<my::observer_ptr<GameObject>>;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto layerArrays() const -> const ObjectArrays&
            {
                return m_objects;
            }
        };
    }  // namespace Object
}  // namespace Game