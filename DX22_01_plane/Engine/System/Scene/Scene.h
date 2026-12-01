#pragma once

#include <deque>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>
#include <unordered_map>

#include "engine/common/NonCopyable.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/object/Object.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// <para>シーンの抽象基底クラス</para>
        /// <para>シーン名を保持し、初期化・更新・終了などの共通操作を定義する</para>
        /// </summary>
        class Scene : private Common::NonCopyable
        {
            TYPE_INFO(Scene);

        public:
            using Name      = std::string;
            using ObjectMap = std::unordered_map<Object::Object::ID, my::observer_ptr<Object::Object>>;

        public:
            explicit Scene(std::string_view name);

            virtual ~Scene();

            // Object::AttachToScene / DetachFromSceneから呼ぶ一覧管理。Objectの所属先自体は変更しない。
            // 所属ObjectはSceneより先に破棄、または登録解除すること。
            [[nodiscard]] bool Register(Object::Object& target);
            void Unregister(Object::Object& target);

            // Systemの終了処理・デストラクタから呼ぶ。終了処理中に直接呼ばない。
            void Close();

            void ReserveDestroy(Object::Object::ID id);
            void ProcessPendingDestroy();

            /// <summary>
            /// シーンが閉じられているかどうかを取得する
            /// </summary>
            /// <returns>閉じられている場合はtrue、そうでない場合はfalse</returns>
            [[nodiscard]] bool IsClosing() const
            {
                return m_isClosing;
            }

            // メインスレッド専用。オーバーライド先でも基底クラスの処理を呼ぶこと。
            virtual void Initialize() = 0;
            virtual void Finalize()   = 0;

            virtual void FixedUpdate() = 0;
            virtual void Update()      = 0;
            virtual void LateUpdate()  = 0;

            virtual void Resume() = 0;

            virtual void LoadAsync();

        public:
            // --- ゲッター ---

            [[nodiscard]] const Name& GetName() const
            {
                return m_name;
            }

            // 一覧の要素は変更不可。列挙順は未規定。登録・解除中に走査しないこと。
            [[nodiscard]] const ObjectMap& GetObjects() const
            {
                return m_objectsByID;
            }

        protected:
            void FinishAsyncLoad();

            virtual void OnLoadAsync() {}
            virtual void OnPostInitialize() {}

        private:
            Name m_name;
            ObjectMap m_objectsByID;

            std::deque<Object::Object::ID> m_pendingDestroy;
            bool m_isClosing;

            bool m_isLoadedAsync;
        };
    }  // namespace Scene
}  // namespace System
