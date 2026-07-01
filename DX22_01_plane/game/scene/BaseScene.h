#pragma once

#include <cassert>
#include <future>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>
#include <unordered_map>

#include "game/object/GameObjectContainer.h"

namespace Game
{
    namespace Component
    {
        class Camera;
    }

    namespace Scene
    {
        /// <summary>
        /// <para>シーンの基底クラス</para>
        /// <para>このクラスを派生してシーンを作る</para>
        /// <para>シーンで使うゲームオブジェクトを登録できる</para>
        /// </summary>
        class BaseScene
        {
        private:
            void DebugDrawHierarchy();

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

            void Update(int fixedUpdateCount = 0);

            virtual void Draw() = 0;

            void Resume();

        public:
            // --- ゲッター ---

            [[nodiscard]] const std::string& name() const
            {
                return m_name;
            }

            [[nodiscard]] auto& gameObjectContainer(this auto& self)
            {
                return self.m_container;
            }
        };
    }  // namespace Scene
}  // namespace Game