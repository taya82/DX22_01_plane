#pragma once

#include <future>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>
#include <unordered_map>

#include "engine/common/TypeInfoMacro.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/system/scene/Scene.h"

namespace Game
{
    namespace Component
    {
        class Camera;
    }

    namespace Scene
    {
        //// <summary>
        /// <para>ゲーム用シーンの基底クラス</para>
        /// <para>シーン内のゲームオブジェクトの保持・更新と、カメラの管理を行う</para>
        /// </summary>
        class GameScene : public System::Scene::Scene
        {
            TYPE_INFO(GameScene, &System::Scene::Scene::s_typeInfo);

        public:
            explicit GameScene(std::string_view name);
            virtual ~GameScene() = default;

            void Initialize() final;
            void Finalize() final;

            void FixedUpdate() final;
            void Update() final;
            void LateUpdate() final;

            void Refresh() final;
            void Resume() final;

        public:
            template<typename T, typename... Args>
            requires std::is_base_of_v<Object::GameObject, T>
            [[nodiscard]] my::observer_ptr<T> AddGameObject(const Object::GameObject::Name& name,
                                                            Core::Layer layer,
                                                            Args&&... args)
            {
                return m_container.AddGameObject<T>(name, layer, this, std::forward<Args>(args)...);
            }

            /// <summary>
            /// <para>シーンにゲームオブジェクトを登録</para>
            /// <para>呼び出し元で必ずstd::futureからポインタを取得し明示的に初期化すること（AddGameObject内では呼ばない）</para>
            /// </summary>
            /// <typeparam name="T">登録するゲームオブジェクトの型</typeparam>
            /// <typeparam name="Args">コンストラクタに渡す引数の型</typeparam>
            /// <param name="name">登録するゲームオブジェクトの名前</param>
            /// <param name="layer">登録するゲームオブジェクトのレイヤー</param>
            /// <param name="args">コンストラクタに渡す引数（可変長）</param>
            /// <returns>Refresh()後にポインタを取得できるstd::future</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<Object::GameObject, T>
            [[nodiscard]] std::future<my::observer_ptr<T>> RequestAddGameObject(const Object::GameObject::Name& name,
                                                                                Core::Layer layer,
                                                                                Args&&... args)
            {
                return m_container.RequestAddGameObject<T>(name, layer, this, std::forward<Args>(args)...);
            }

        protected:
            // ゲームオブジェクトを格納するコンテナ
            Game::Object::GameObjectContainer m_container;
            // カメラ
            std::unordered_map<std::string, my::observer_ptr<Component::Camera>> m_cameras;

        private:
#ifdef _DEBUG
            std::string m_debugName;
#endif

        private:
#ifdef _DEBUG
            void DebugDrawHierarchy();
#endif

            // 派生先はこれらをオーバーライドし、基底クラスで自動的に呼ばれるようにする

            virtual void OnInitialize() {}
            virtual void OnFinalize() {}
            virtual void OnUpdate() {}
            virtual void OnResume() {}
        };
    }  // namespace Scene
}  // namespace Game