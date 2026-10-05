#pragma once

#include <my/observer_ptr.h>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "engine/common/TypeInfoMacro.h"

namespace System
{
    namespace Object
    {
        class Object;
    }

    namespace Scene
    {
        /// <summary>
        /// <para>シーンの抽象基底クラス</para>
        /// <para>シーン名を保持し、初期化・更新・終了などの共通操作を定義する</para>
        /// </summary>
        class Scene
        {
            TYPE_INFO(Scene);

        public:
            using Name = std::string;

        public:
            explicit Scene(std::string_view name);

            virtual ~Scene();

            // 登録先のアドレスと非所有参照を安定させる。
            Scene(const Scene&)            = delete;
            Scene& operator=(const Scene&) = delete;
            Scene(Scene&&)                 = delete;
            Scene& operator=(Scene&&)      = delete;

            // Object::AttachToScene / DetachFromSceneから呼ぶ一覧管理。Objectの所属先自体は変更しない。
            // 所属ObjectはSceneより先に破棄、または登録解除すること。
            void Register(Object::Object& target);
            void Unregister(Object::Object& target);

            virtual void Initialize() = 0;
            virtual void Finalize()   = 0;

            virtual void FixedUpdate() = 0;
            virtual void Update()      = 0;
            virtual void LateUpdate()  = 0;

            virtual void Refresh() = 0;
            virtual void Resume()  = 0;

        public:
            /// --- ゲッター ---

            [[nodiscard]] const Name& GetName() const
            {
                return m_name;
            }

            // 一覧の要素は変更不可。登録・解除後は取得し直すこと。
            [[nodiscard]] std::span<const my::observer_ptr<Object::Object>> GetObjects() const
            {
                return m_objects;
            }

        private:
            Name m_name;
            std::vector<my::observer_ptr<Object::Object>> m_objects;  // 所属するObject一覧

#ifdef _DEBUG
            void DebugDrawObjects();
            std::string m_debugObjectsName;
            char m_debugObjectFilter[128] {};
#endif
        };
    }  // namespace Scene
}  // namespace System
