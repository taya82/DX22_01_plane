#pragma once

#include <algorithm>
#include <array>
#include <my/observer_ptr.h>
#include <type_traits>
#include <unordered_map>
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
        /// <para>生存中のコンテナを管理し、全コンテナを対象とする検索用の収集も行う</para>
        /// <para>ゲームオブジェクトを使用する側がこのクラスからゲームオブジェクトを取得する</para>
        /// </summary>
        class GameObjectContainer : private Common::NonCopyable
        {
        public:
            static constexpr size_t LAYER_COUNT = static_cast<size_t>(Core::Layer::LAYER_MAX);

            using ObjectList   = std::vector<my::observer_ptr<GameObject>>;
            using ObjectArrays = std::array<ObjectList, LAYER_COUNT>;

        public:
            GameObjectContainer();
            ~GameObjectContainer();

            void Refresh();
            void Clear();

        public:
            // --- 登録・解除系メソッド ---

            /// <summary>
            /// <para>ゲームオブジェクトの登録</para>
            /// <para>登録後に初期化し、破棄予約されていなければ有効化する</para>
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
                if (static_cast<size_t>(layer) >= LAYER_COUNT)
                {
                    System::Debug::Logger::Error("Invalid GameObject layer");
                    return nullptr;
                }
                if (!name.empty())
                {
                    const auto it = m_namedObjects.find(name);
                    if (it != m_namedObjects.end() && GameObject::FindByID(it->second))
                    {
                        return nullptr;
                    }
                }

                auto object = GameObject::Instantiate<T>(layer, scene, std::forward<Args>(args)...);
                if (!object)
                {
                    return nullptr;
                }

                if (!name.empty())
                {
                    object->SetName(name);
                }

                auto& pending = m_pendingObjects.at(static_cast<size_t>(object->GetLayer()));

                // 名前索引の登録後に参照追加が失敗しないよう、先に容量を確保する。
                if (pending.size() == pending.capacity())
                {
                    pending.reserve(pending.size() + std::max(pending.size(), size_t {1}));
                }
                if (!name.empty())
                {
                    m_namedObjects.insert_or_assign(name, object->GetId());
                }

                pending.emplace_back(object);

                object->Initialize();

                if (!object->IsPendingDestroy())
                {
                    object->Activation();
                }

                return object;
            }

            // ゲームオブジェクトの参照を取り除く
            void DetachGameObject(my::observer_ptr<GameObject> object);

        public:
            // 登録されている全てのゲームオブジェクトを一つの配列にまとめて取得するヘルパー関数
            [[nodiscard]] auto CollectAllGameObjects() const -> std::vector<my::observer_ptr<GameObject>>;

            // 生存中の全コンテナから、登録順の逆順でゲームオブジェクトを収集する
            [[nodiscard]] static auto CollectGameObjectsFromAllContainers()
                -> std::vector<my::observer_ptr<GameObject>>;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetLayerArrays() const -> const ObjectArrays&
            {
                return m_objects;
            }

        private:
            // 更新中の追加はpendingへ、実体の破棄と参照解除は更新走査の終了後に行う。
            // 生成したオブジェクトをレイヤーごとに格納する配列
            ObjectArrays m_objects;
            // 生成予定（次フレーム）のオブジェクトを格納する配列
            ObjectArrays m_pendingObjects;

            std::unordered_map<GameObject::Name, GameObject::ID> m_namedObjects;

        private:
            // --- ゲッター ---

            // 生存中のコンテナ一覧（所有権は持たない）
            [[nodiscard]] static auto GetContainers() -> std::vector<my::observer_ptr<GameObjectContainer>>&
            {
                static std::vector<my::observer_ptr<GameObjectContainer>> s_containers;
                return s_containers;
            }
        };
    }  // namespace Object
}  // namespace Game
