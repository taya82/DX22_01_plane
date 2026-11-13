#pragma once

#include <algorithm>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <type_traits>
#include <vector>

#include "GameObjectSearch.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/component/Component.h"
#include "engine/system/debug/Logger.h"
#include "engine/system/object/Behaviour.h"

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
        class Transform;
    }

    namespace Object
    {
        /// <summary>
        /// ゲームオブジェクトを表現する抽象クラス
        /// </summary>
        class GameObject : public System::Object::Behaviour
        {
            TYPE_INFO(GameObject, &System::Object::Behaviour::s_typeInfo);

        public:
            explicit GameObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~GameObject() = 0;

            virtual void Update();
            virtual void LateUpdate();
            virtual void FixedUpdate();

            void Activation() final;
            void Deactivation() final;

            /// <summary>
            /// コンテナが遅延生成を反映した後に呼び、シーンへの追加完了を通知する
            /// </summary>
            void AddedToScene()
            {
                m_isInScene = true;
            }

            /// <summary>
            /// コンテナが参照を解除したとき、シーンからの解除完了を通知する
            /// </summary>
            void DetachedFromScene()
            {
                m_isInScene = false;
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
                if (IsPendingDestroy() || !GetScene())
                {
                    System::Debug::Logger::Error("Cannot add a component to an unavailable owner");
                    return nullptr;
                }

                auto component = Component::Component::Instantiate<T>(*this, std::forward<Args>(args)...);
                if (!component)
                {
                    return nullptr;
                }

                m_components.emplace_back(component);

                component->Initialize();

                if (!IsPendingDestroy() && !component->IsPendingDestroy())
                {
                    component->Activation();
                }

                return component;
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
                for (auto comp : m_components)
                {
                    if (comp->IsPendingDestroy() || !comp->GetTypeInfo().is_derived_from(T::s_typeInfo))
                    {
                        continue;
                    }

                    return static_cast<T*>(comp.get());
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

                for (auto comp : m_components)
                {
                    if (comp->IsPendingDestroy() || !comp->GetTypeInfo().is_derived_from(T::s_typeInfo))
                    {
                        continue;
                    }

                    result.emplace_back(static_cast<T*>(comp.get()));
                }

                return result;
            }

            // コンポーネントの参照を取り除く
            void DetachComponent(my::observer_ptr<Component::Component> component);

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

                for (auto obj : CollectSearchTargets())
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

                for (auto obj : CollectSearchTargets())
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

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetGameScene() const -> my::observer_ptr<Scene::GameScene>
            {
                return m_pGameScene;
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
            Core::Layer m_layer;

            my::observer_ptr<Game::Component::Transform> m_pTransform;

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            using ComponentContainer = std::vector<my::observer_ptr<Component::Component>>;

        private:
            ComponentContainer m_components;
            my::observer_ptr<Scene::GameScene> m_pGameScene;
            bool m_isInScene;

        private:
            void RefreshComponentsActiveState();
        };
    }  // namespace Object
}  // namespace Game
