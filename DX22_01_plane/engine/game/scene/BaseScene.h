#pragma once

#include <cassert>
#include <future>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>
#include <unordered_map>

#include "engine/common/TypeInfoMacro.h"
#include "engine/game/object/GameObjectContainer.h"

namespace Game
{
    namespace Component
    {
        class Camera;
    }

    namespace Scene
    {
        class SceneStack;

        /// <summary>
        /// <para>シーンの基底クラス</para>
        /// <para>このクラスを派生してシーンを作る</para>
        /// <para>シーンで使うゲームオブジェクトを登録できる</para>
        /// </summary>
        class BaseScene
        {
            TYPE_INFO(BaseScene);

            friend class SceneStack;

        private:
            void DebugDrawHierarchy();

            void FixedUpdate();
            void EndFixedStep();
            void Update();
            void LateUpdate();
            void Refresh();

            // 派生先はこれらをオーバーライドし、基底クラスで自動的に呼ばれるようにする

            virtual void OnInitialize() {}
            virtual void OnFinalize() {}

            virtual void OnUpdate() {}

            virtual void OnResume() {}

        protected:
            std::string m_name;

            // ゲームオブジェクトを格納するコンテナ
            Game::Object::GameObjectContainer m_container;
            // カメラ
            std::unordered_map<std::string, my::observer_ptr<Component::Camera>> m_cameras;

        public:
            BaseScene(std::string_view name = "BaseScene");
            virtual ~BaseScene() = default;

            void Initialize();
            void Finalize();

            virtual void Draw() = 0;

            void Resume();

        public:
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
            [[nodiscard]] std::future<my::observer_ptr<T>> AddGameObject(const Object::GameObject::Name& name,
                                                                         Core::Layer layer,
                                                                         Args&&... args)
            {
                return m_container.RequestAddGameObject(name, layer, args);
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] const std::string& name() const
            {
                return m_name;
            }
        };
    }  // namespace Scene
}  // namespace Game
