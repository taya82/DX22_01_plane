#pragma once

#include <array>
#include <functional>
#include <future>
#include <memory>
#include <my/observer_ptr.h>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include "GameObject.h"
#include "engine/common/NonCopyable.h"
#include "engine/game/core/Layer.h"

namespace Game
{
    namespace Scene
    {
        class GameScene;
    }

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
            using IDSet        = std::unordered_set<GameObject::ID>;
            using NameSet      = std::unordered_set<GameObject::Name>;

        public:
            GameObjectContainer();
            ~GameObjectContainer();

            void Refresh();
            void Clear();

        public:
            // --- 登録系メソッド ---

            /// <summary>
            /// <para>ゲームオブジェクトの登録</para>
            /// <para>呼び出し元で必ず明示的に初期化すること（AddGameObject内では呼ばない）</para>
            /// </summary>
            /// <typeparam name="T">登録するゲームオブジェクトの型</typeparam>
            /// <typeparam name="Args">コンストラクタに渡す引数の型</typeparam>
            /// <param name="name">登録するゲームオブジェクトの名前</param>
            /// <param name="layer">登録するゲームオブジェクトのレイヤー</param>
            /// <param name="scene">登録するゲームオブジェクトの所属しているシーン</param>
            /// <param name="args">コンストラクタに渡す引数（可変長）</param>
            /// <returns>
            /// <para>登録に成功した場合はゲームオブジェクトのポインタ</para>
            /// <para>失敗した場合はnullptrを返す</para>
            /// </returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] my::observer_ptr<T> AddGameObject(const GameObject::Name& name,
                                                            Core::Layer layer,
                                                            my::observer_ptr<Scene::GameScene> scene,
                                                            Args&&... args)
            {
                auto obj = std::make_unique<T>(layer, scene, std::forward<Args>(args)...);
                my::observer_ptr<T> obsPtr(obj);

                // ゲームオブジェクトのIDを取得
                GameObject::ID id = obsPtr->GetId();

                // 無効なIDまたは既に同じIDが登録されている場合はnullptrを返す
                if (id == GameObject::INVALID_ID || m_idSet.contains(id))
                {
                    return nullptr;
                }

                // 名前が空でない場合は名前を登録
                if (!name.empty())
                {
                    // 同じ名前のゲームオブジェクトが既に存在する場合はnullptrを返す
                    if (m_nameSet.contains(name))
                    {
                        return nullptr;
                    }

                    // 名前を登録してゲームオブジェクトに名前をセット
                    m_nameSet.emplace(name);
                    obsPtr->SetName(name);
                }

                // IDを登録
                m_idSet.emplace(id);

                // レイヤーを元に配列に格納
                auto index = static_cast<size_t>(obsPtr->GetLayer());
                m_objects[index].emplace_back(std::move(obj));

                return obsPtr;
            }

            /// <summary>
            /// <para>ゲームオブジェクトを遅延登録</para>
            /// <para>呼び出し元で必ずstd::futureからポインタを取得し明示的に初期化すること（AddGameObject内では呼ばない）</para>
            /// </summary>
            /// <typeparam name="T">登録するゲームオブジェクトの型</typeparam>
            /// <typeparam name="Args">コンストラクタに渡す引数の型</typeparam>
            /// <param name="name">登録するゲームオブジェクトの名前</param>
            /// <param name="layer">登録するゲームオブジェクトのレイヤー</param>
            /// <param name="scene">登録するゲームオブジェクトの所属しているシーン</param>
            /// <param name="args">コンストラクタに渡す引数（可変長）</param>
            /// <returns>Refresh()後にポインタを取得できるstd::future</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] std::future<my::observer_ptr<T>> RequestAddGameObject(const GameObject::Name& name,
                                                                                Core::Layer layer,
                                                                                my::observer_ptr<Scene::GameScene> scene,
                                                                                Args&&... args)
            {
                auto promise                            = std::make_shared<std::promise<my::observer_ptr<T>>>();
                std::future<my::observer_ptr<T>> future = promise->get_future();

                m_delayCreates.emplace_back(
                    [this, promise, name, layer, scene, ... args = std::forward<Args>(args)]() mutable
                    {
                        my::observer_ptr<T> result = this->AddGameObject<T>(name, layer, scene, std::move(args)...);
                        promise->set_value(result);
                    });

                return future;
            }

        public:
            // 登録されている全てのゲームオブジェクトを一つの配列にまとめて取得するヘルパー関数
            [[nodiscard]] auto CollectAllGameObjects() const -> std::vector<my::observer_ptr<GameObject>>;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetLayerArrays() const -> const ObjectArrays&
            {
                return m_objects;
            }

        private:
            // 生成したオブジェクトをレイヤーごとに格納する配列
            ObjectArrays m_objects;

            // ID重複チェック用セット
            IDSet m_idSet;
            // 名前重複チェック用セット
            NameSet m_nameSet;

            // 遅延生成リスト
            std::vector<std::function<void()>> m_delayCreates;

        private:
            // 無効なオブジェクトを削除する
            void DeleteInvalidObjects();
        };
    }  // namespace Object
}  // namespace Game