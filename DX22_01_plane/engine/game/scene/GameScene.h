#pragma once

#include <future>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>

#include "engine/common/TypeInfoMacro.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/system/scene/Scene.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// <para>ゲーム用シーンの基底クラス</para>
        /// <para>シーン内のゲームオブジェクトの保持・更新を行う</para>
        /// </summary>
        class GameScene : public System::Scene::Scene
        {
            TYPE_INFO(GameScene, &System::Scene::Scene::s_typeInfo);

        public:
            explicit GameScene(std::string_view name);
            ~GameScene() override;

            void Initialize() final;
            void Finalize() final;

            void FixedUpdate() final;
            void Update() final;
            void LateUpdate() final;

            void Resume() final;

        public:
            /// <summary>
            /// <para>シーンにゲームオブジェクトを登録</para>
            /// <para>初期化・有効化まで行う。初期化中に破棄予約された場合は有効化しない。</para>
            /// </summary>
            /// <typeparam name="T">登録するゲームオブジェクトの型</typeparam>
            /// <typeparam name="Args">コンストラクタに渡す引数の型</typeparam>
            /// <param name="name">登録するゲームオブジェクトの名前</param>
            /// <param name="layer">登録するゲームオブジェクトのレイヤー</param>
            /// <param name="args">コンストラクタに渡す引数（可変長）</param>
            /// <returns>ゲームオブジェクトのポインタ</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<Object::GameObject, T>
            [[nodiscard]] my::observer_ptr<T> AddGameObject(const Object::GameObject::Name& name,
                                                            Core::Layer layer,
                                                            Args&&... args)
            {
                return m_container.AddGameObject<T>(name, layer, this, std::forward<Args>(args)...);
            }

        public:
            // --- ゲッター ---
            [[nodiscard]] Game::Object::GameObjectContainer& GetContainer()
            {
                return m_container;
            }

        protected:
            // ゲームオブジェクトを格納するコンテナ
            Game::Object::GameObjectContainer m_container;

        private:
            // 派生先はこれらをオーバーライドし、基底クラスで自動的に呼ばれるようにする

            virtual void OnInitialize() {}
            virtual void OnFinalize() {}
            virtual void OnUpdate() {}
            virtual void OnResume() {}

        private:
#ifdef _DEBUG
            std::string m_debugName;
            Object::GameObject::ID m_debugSelectedObjectID = Object::GameObject::INVALID_ID;

            void DebugDrawHierarchy();
#endif
        };
    }  // namespace Scene
}  // namespace Game
