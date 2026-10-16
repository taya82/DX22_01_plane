#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <my/observer_ptr.h>
#include <string>
#include <type_traits>
#include <utility>

#include "engine/common/NonCopyable.h"
#include "engine/common/TypeInfoMacro.h"

namespace System
{
    namespace Scene
    {
        class Scene;
    }
}  // namespace System

namespace System
{
    namespace Object
    {
        /// <summary>
        /// 名前・ID・所属シーンを持つオブジェクトの共通基底
        /// </summary>
        class Object : private Common::NonCopyable
        {
            TYPE_INFO(Object);

        public:
            using ID   = uint64_t;
            using Name = std::string;

            static constexpr ID INVALID_ID = 0;

        public:
            explicit Object(my::observer_ptr<Scene::Scene> scene);
            virtual ~Object() = 0;

            void Initialize();
            void Finalize();

            /// <summary>
            /// 指定された型のオブジェクトを新規生成する
            /// </summary>
            /// <typeparam name="T">生成するオブジェクトの型</typeparam>
            /// <param name="args">生成に使用する引数</param>
            /// <returns>生成されたオブジェクトのポインタ</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<Object, T>
            [[nodiscard]] static my::observer_ptr<T> Instantiate(Args&&... args)
            {
                auto object = InstantiateObject(
                    [&]() -> std::unique_ptr<Object>
                    {
                        return std::make_unique<T>(std::forward<Args>(args)...);
                    });
                return static_cast<T*>(object.get());
            }

            // 更新スレッドから呼ぶ。nullptrと重複予約は無視し、実際の削除は更新終了時に行う。
            // Sceneに所属し、ObjectStorageが所有するObjectのみ予約できる。
            static void Destroy(my::observer_ptr<Object> target);

            // 終了処理内で関連Objectを即時破棄する。通常はDestroyを使う。
            static void DestroyNow(my::observer_ptr<Object> target);

            /// <summary>
            /// 指定されたIDのオブジェクトを検索する
            /// </summary>
            /// <typeparam name="T">検索するオブジェクトの型</typeparam>
            /// <param name="id">検索するオブジェクトのID</param>
            /// <returns>見つかったオブジェクトのポインタ、見つからなかった場合はnullptr</returns>
            template<typename T = Object>
            requires std::is_base_of_v<Object, T>
            [[nodiscard]] static my::observer_ptr<T> FindByID(ID id)
            {
                auto object = FindObjectByID(id);
                if (!object || !object->GetTypeInfo().is_derived_from(T::s_typeInfo))
                {
                    return nullptr;
                }

                return static_cast<T*>(object.get());
            }

            /// <summary>
            /// オブジェクトが破棄予約されているかどうかを取得する
            /// </summary>
            /// <returns>破棄予約されている場合はtrue、そうでない場合はfalse</returns>
            [[nodiscard]] bool IsPendingDestroy() const
            {
                return m_isPendingDestroy;
            }

            /// <summary>
            /// オブジェクトが存在しているかどうかを取得する
            /// </summary>
            /// <returns>存在している場合はtrue、そうでない場合はfalse</returns>
            // 更新・描画判定用。observer_ptrの参照先の寿命を検証する関数ではない。
            [[nodiscard]] bool IsExistence() const
            {
                return !m_isPendingDestroy;
            }

            bool operator==(const Object& other) const
            {
                return m_id == other.m_id;
            }
            bool operator!=(const Object& other) const
            {
                return m_id != other.m_id;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] ID GetId() const
            {
                return m_id;
            }

            [[nodiscard]] const Name& GetName() const
            {
                return m_name;
            }

            [[nodiscard]] my::observer_ptr<Scene::Scene> GetScene() const
            {
                return m_pScene;
            }

            // --- セッター ---

            void SetName(const Name& name)
            {
                m_name = name;
            }

        protected:
            virtual void OnAwake() {}
            virtual void OnDestroy() {}

            // 所属先を変更する。同じシーンへの再登録は何もしない。
            void AttachToScene(Scene::Scene& scene);

            // 所属を解除する。未所属でも呼び出せる。
            void DetachFromScene();

        private:
            // factoryは同期実行され、保存されない。Storageのロック内で生成・登録する。
            [[nodiscard]] static my::observer_ptr<Object> InstantiateObject(
                const std::function<std::unique_ptr<Object>()>& factory);

            // Storageへの依存をcpp内に閉じるための検索実装。
            [[nodiscard]] static my::observer_ptr<Object> FindObjectByID(ID id);

        private:
            ID m_id;
            Name m_name;

            bool m_isPendingDestroy;

            my::observer_ptr<Scene::Scene> m_pScene;

            static inline std::atomic<ID> s_nextID {1};
        };
    }  // namespace Object
}  // namespace System
