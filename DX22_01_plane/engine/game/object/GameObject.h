#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <type_traits>
#include <vector>

#include "engine/common/TypeInfoMacro.h"
#include "engine/game/core/Behaviour.h"

namespace Game
{
    namespace Core
    {
        enum class Layer;
    }
    namespace Scene
    {
        class GameScene;
    }
    namespace Component
    {
        class Component;
        class Transform;
    }  // namespace Component

    namespace Object
    {
        class GameObject;

        // GameObjectRegistry へのヘッダー依存を避けるための、GameObject::Find系用の橋渡し関数
        [[nodiscard]] std::vector<my::observer_ptr<GameObject>> CollectRegisteredGameObjects();

        /// <summary>
        /// ゲームオブジェクトを表現する抽象クラス
        /// </summary>
        class GameObject : public Core::Behaviour
        {
            TYPE_INFO(GameObject, &Core::Behaviour::s_typeInfo);

        public:
            explicit GameObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~GameObject() = 0;

            void Initialize() override;
            void Finalize() override;

            void Update() override;
            void LateUpdate() override;
            void FixedUpdate() override;

            /// <summary>
            /// コンテナが遅延生成を反映した後に呼び、シーンへの追加完了を通知する
            /// </summary>
            void AddedToScene()
            {
                m_isInScene = true;
            }

            // 遅延生成をコンテナへ反映するまでは描画対象にしない。
            [[nodiscard]] bool IsInScene() const
            {
                return m_isInScene;
            }

        public:
            // ---コンポーネントに関するメソッド---

            /// <summary>
            /// コンポーネントの追加
            /// </summary>
            /// <typeparam name="T">追加するコンポーネントの型</typeparam>
            /// <typeparam name="Args">コンポーネントのコンストラクタに渡す引数の型</typeparam>
            /// <param name="args">コンポーネントのコンストラクタに渡す引数（可変長）</param>
            /// <returns>追加したコンポーネントのポインタ</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<Component::Component, T>
            my::observer_ptr<T> AddComponent(Args&&... args)
            {
                auto comp = std::make_unique<T>(std::forward<Args>(args)...);
                my::observer_ptr<T> obsPtr(comp);

                // コンテナに格納
                m_components.emplace_back(std::move(comp));

                obsPtr->SetOwner(this);

                obsPtr->Initialize();

                // Component自身を有効にする
                obsPtr->Activation();

                return obsPtr;
            }

            /// <summary>
            /// コンポーネントの取得
            /// </summary>
            /// <typeparam name="T">取得するコンポーネントの型</typeparam>
            /// <returns>
            /// <para>登録されているコンポーネントのうち型Tにキャストできる最初のもののポインタ</para>
            /// <para>該当するコンポーネントがなければnullptrを返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<Component::Component, T>
            [[nodiscard]] my::observer_ptr<T> FindComponent() const
            {
                // 取得したい型の情報を取得
                const my::type_info& targetTypeInfo = T::s_typeInfo;

                for (const auto& comp : m_components)
                {
                    // 型情報をチェック
                    if (comp->GetTypeInfo().is_derived_from(targetTypeInfo))
                    {
                        my::observer_ptr<T> casted = static_cast<T*>(comp.get());
                        return casted;
                    }
                }

                return nullptr;
            }

            /// <summary>
            /// 同じクラスのコンポーネントを一つの配列にまとめて取得する
            /// </summary>
            /// <typeparam name="T">取得するコンポーネントの型</typeparam>
            /// <returns>
            /// <para>登録されているコンポーネントのうち型Tにキャストできるもののポインタの配列</para>
            /// <para>該当するコンポーネントがなければ空の配列を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<Component::Component, T>
            [[nodiscard]] std::vector<my::observer_ptr<T>> FindComponents() const
            {
                std::vector<my::observer_ptr<T>> result;

                // 取得したい型の情報を取得
                const my::type_info& targetTypeInfo = T::s_typeInfo;

                for (const auto& comp : m_components)
                {
                    // 型情報をチェック
                    if (comp->GetTypeInfo().is_derived_from(targetTypeInfo))
                    {
                        my::observer_ptr<T> casted = static_cast<T*>(comp.get());
                        result.emplace_back(casted);
                    }
                }

                return result;
            }

        public:
            // -- ゲームオブジェクトに関するメソッド ---

            /// <summary>
            /// 条件を満たす最初のオブジェクトを取得する
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="predicate">検索条件のラムダ（省略で型一致のみ）</param>
            /// <returns>
            /// <para>該当するオブジェクトのポインタ</para>
            /// <para>存在しなければ nullptr を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] static my::observer_ptr<T> Find(std::function<bool(my::observer_ptr<T>)> predicate = nullptr)
            {
                // 取得したい型の情報を取得
                const my::type_info& targetTypeInfo = T::s_typeInfo;

                for (auto obj : CollectRegisteredGameObjects())
                {
                    if (!obj || !obj->IsExistence())
                    {
                        continue;
                    }

                    // 型情報をチェック
                    if (obj->GetTypeInfo().is_derived_from(targetTypeInfo))
                    {
                        my::observer_ptr<T> casted = static_cast<T*>(obj.get());

                        if (!predicate || predicate(casted))
                        {
                            return casted;
                        }
                    }
                }

                return nullptr;
            }

            /// <summary>
            /// 条件を満たす全てのオブジェクトを取得する
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="predicate">検索条件のラムダ（省略で型一致のみ）</param>
            /// <returns>
            /// <para>該当するオブジェクトのポインタの配列</para>
            /// <para>存在しなければ空の配列を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] static std::vector<my::observer_ptr<T>> FindAll(
                std::function<bool(my::observer_ptr<T>)> predicate = nullptr)
            {
                std::vector<my::observer_ptr<T>> result;

                // 取得したい型の情報を取得
                const my::type_info& targetTypeInfo = T::s_typeInfo;

                for (auto obj : CollectRegisteredGameObjects())
                {
                    if (!obj || !obj->IsExistence())
                    {
                        continue;
                    }

                    // 型情報をチェック
                    if (obj->GetTypeInfo().is_derived_from(targetTypeInfo))
                    {
                        my::observer_ptr<T> casted = static_cast<T*>(obj.get());

                        if (!predicate || predicate(casted))
                        {
                            result.emplace_back(casted);
                        }
                    }
                }

                return result;
            }

            /// <summary>
            /// 指定された名前に対応するオブジェクトを取得する
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="name">検索するオブジェクトの名前</param>
            /// <returns>
            /// <para>該当する名前のオブジェクトのポインタ</para>
            /// <para>存在しなければ nullptr を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] static my::observer_ptr<T> FindByName(const GameObject::Name& name)
            {
                return Find<T>(
                    [&name](my::observer_ptr<T> obj)
                    {
                        return obj && obj->GetName() == name;
                    });
            }

            /// <summary>
            /// 指定されたIDに対応するオブジェクトを取得する
            /// </summary>
            /// <typeparam name="T">取得するオブジェクトの型</typeparam>
            /// <param name="id">検索するオブジェクトのID</param>
            /// <returns>
            /// <para>該当するIDのオブジェクトのポインタ</para>
            /// <para>存在しなければ nullptr を返す</para>
            /// </returns>
            template<typename T>
            requires std::is_base_of_v<GameObject, T>
            [[nodiscard]] static my::observer_ptr<T> FindByID(const GameObject::ID& id)
            {
                return Find<T>(
                    [&id](my::observer_ptr<T> obj)
                    {
                        return obj && obj->GetId() == id;
                    });
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetScene() const -> my::observer_ptr<Scene::GameScene>
            {
                return m_pScene;
            }

            [[nodiscard]] auto GetLayer() const -> Core::Layer
            {
                return m_layer;
            }

            [[nodiscard]] auto GetTransform(this auto& self)
            {
                return my::observer_ptr(self.m_pTransform);
            }

        protected:
            using ComponentContainer = std::vector<std::unique_ptr<Component::Component>>;

        protected:
            Core::Layer m_layer;
            ComponentContainer m_components;

            my::observer_ptr<Scene::GameScene> m_pScene;

            my::observer_ptr<Game::Component::Transform> m_pTransform;

        protected:
            void OnEnable() override;
            void OnDisable() override;

        private:
            bool m_isInScene;

            void DeleteInvalidComponents();
        };
    }  // namespace Object
}  // namespace Game
