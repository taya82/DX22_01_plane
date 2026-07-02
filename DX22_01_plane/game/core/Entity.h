#pragma once

#include <atomic>
#include <cstdint>
#include <string>

#include "common/NonCopyable.h"
#include "common/TypeInfoMacro.h"

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// エンティティを表すクラス
        /// </summary>
        class Entity : private Common::NonCopyable
        {
            TYPE_INFO(Entity);

        public:
            // 型定義
            using ID   = uint64_t;
            using Name = std::string;

        private:
            ID m_id;
            Name m_name;
            bool m_isExistence;
            bool m_isActive;

            // 次に割り振るIDを管理する変数
            static inline std::atomic<ID> s_nextID {1};

        private:
            virtual void OnEnable() {}
            virtual void OnDisable() {}

        public:
            static constexpr ID INVALID_ID = 0;

        public:
            Entity() :
                m_id(s_nextID.fetch_add(1)),
                m_name(),
                m_isExistence(true),
                m_isActive(true)
            {}
            virtual ~Entity() = 0;

            virtual void Initialize() {};
            virtual void Finalize() {};

            virtual void Update() {};
            virtual void LateUpdate() {}
            virtual void FixedUpdate() {}

            void Activation();
            void Deactivation();

            /// <summary>
            /// エンティティを破棄する
            /// </summary>
            void Destroy()
            {
                m_isExistence = false;
            }

            /// <summary>
            /// エンティティが存在しているかどうか
            /// </summary>
            /// <returns>存在していればtrue、存在していなければfalseを返す</returns>
            [[nodiscard]] bool IsExistence() const
            {
                return m_isExistence;
            }

            /// <summary>
            /// エンティティが有効かどうか
            /// </summary>
            /// <returns>有効であればtrue、無効であればfalseを返す</returns>
            [[nodiscard]] bool IsActive() const
            {
                return m_isActive;
            }

            // IDで比較するための演算子オーバーロード
            bool operator==(const Entity& other) const
            {
                return m_id == other.m_id;
            }
            bool operator!=(const Entity& other) const
            {
                return m_id != other.m_id;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] ID id() const
            {
                return m_id;
            }

            [[nodiscard]] const Name& name() const
            {
                return m_name;
            }

            // --- セッター ---

            void SetName(const Name& n)
            {
                m_name = n;
            }
        };
    }  // namespace Core
}  // namespace Game