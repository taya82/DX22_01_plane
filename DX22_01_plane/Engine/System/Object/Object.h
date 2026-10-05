#pragma once

#include <atomic>
#include <cstdint>
#include <my/observer_ptr.h>
#include <string>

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
            using ID                       = uint64_t;
            using Name                     = std::string;
            static constexpr ID INVALID_ID = 0;

        public:
            explicit Object(my::observer_ptr<Scene::Scene> scene);
            virtual ~Object() = 0;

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
            // 所属先を変更する。同じシーンへの再登録は何もしない。
            void AttachToScene(Scene::Scene& scene);

            // 所属を解除する。未所属でも呼び出せる。
            void DetachFromScene();

        private:
            ID m_id;
            Name m_name;
            my::observer_ptr<Scene::Scene> m_pScene;

            static inline std::atomic<ID> s_nextID {1};
        };
    }  // namespace Object
}  // namespace System
