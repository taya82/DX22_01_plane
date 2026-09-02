#pragma once

#include <atomic>
#include <cstdint>
#include <string>

#include "engine/common/NonCopyable.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// ライフサイクルと有効状態を持つ基底クラス
        /// </summary>
        class Behaviour : private Common::NonCopyable
        {
            TYPE_INFO(Behaviour);

        public:
            using ID   = uint64_t;
            using Name = std::string;

            static constexpr ID INVALID_ID = 0;

        public:
            Behaviour() :
                m_id(s_nextID.fetch_add(1)),
                m_name(),
                m_isExistence(true),
                m_isActive(false)
            {}
            virtual ~Behaviour() = 0;

            virtual void Initialize() {};
            virtual void Finalize() {};

            virtual void Update() {};
            virtual void LateUpdate() {}
            virtual void FixedUpdate() {}

            void Activation();
            void Deactivation();

            /// <summary>
            /// このオブジェクトを破棄予定にする
            /// </summary>
            void Destroy()
            {
                m_isExistence = false;
            }

            /// <summary>
            /// このオブジェクト自身が破棄予定でないかどうか
            /// </summary>
            /// <returns>破棄予定でなければ true、破棄予定であれば false</returns>
            [[nodiscard]] bool IsExistence() const
            {
                return m_isExistence;
            }

            /// <summary>
            /// このオブジェクト自身が有効かどうか
            /// </summary>
            /// <returns>有効であればtrue、無効であればfalseを返す</returns>
            [[nodiscard]] bool IsActive() const
            {
                return m_isActive;
            }

            // IDで比較するための演算子オーバーロード
            bool operator==(const Behaviour& other) const
            {
                return m_id == other.m_id;
            }
            bool operator!=(const Behaviour& other) const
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

            // --- セッター ---

            void SetName(const Name& n)
            {
                m_name = n;
            }

        protected:
            virtual void OnEnable() {}
            virtual void OnDisable() {}

            virtual void OnActiveChanged();

        private:
            ID m_id;
            Name m_name;
            bool m_isExistence;
            bool m_isActive;

            // 次に割り振るIDを管理する変数
            static inline std::atomic<ID> s_nextID {1};
        };
    }  // namespace Core
}  // namespace Game