#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <string>
#include <type_traits>
#include <vector>

#include "game/core/Entity.h"

namespace Game
{
    namespace Core
    {
        enum class Layer;
    }
    namespace Component
    {
        class Component;
        class Transform;
    }  // namespace Component

    namespace Object
    {
        /// <summary>
        /// ゲームオブジェクトを表現する抽象クラス
        /// </summary>
        class GameObject : public Core::Entity
        {
        private:
            using ComponentContainer = std::vector<std::unique_ptr<Component::Component>>;

        protected:
            Core::Layer m_layer;
            ComponentContainer m_components;

            my::observer_ptr<Game::Component::Transform> m_pTransform;

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Core::Entity::s_typeInfo};

        public:
            explicit GameObject(Core::Layer layer);
            ~GameObject() override;

            void Initialize() override;
            void Finalize() override;

            void Update() override;
            void LateUpdate() override;
            void FixedUpdate() override;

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

                // 所有権の設定
                obsPtr->SetOwner(this);
                // コンポーネントの初期化
                obsPtr->Initialize();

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
                    if (comp->typeInfo().is_derived_from(targetTypeInfo))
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
                    if (comp->typeInfo().is_derived_from(targetTypeInfo))
                    {
                        my::observer_ptr<T> casted = static_cast<T*>(comp.get());
                        result.emplace_back(casted);
                    }
                }

                return result;
            }

            // コンポーネントを削除
            void RemoveComponent(my::observer_ptr<Game::Component::Component> target);
            // 全てのコンポーネントを削除
            void RemoveAllComponents();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return GameObject::s_typeInfo;
            }

            [[nodiscard]] auto layer() const -> Core::Layer
            {
                return m_layer;
            }

            [[nodiscard]] auto transform(this auto& self)
            {
                return my::observer_ptr(self.m_pTransform);
            }
        };
    }  // namespace Object
}  // namespace Game