#pragma once

#include "engine/system/object/Object.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// ライフサイクルと有効状態を持つ基底クラス
        /// </summary>
        class Behaviour : public System::Object::Object
        {
            TYPE_INFO(Behaviour, &System::Object::Object::s_typeInfo);

        public:
            explicit Behaviour(my::observer_ptr<System::Scene::Scene> scene = nullptr) :
                System::Object::Object(scene),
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

        protected:
            virtual void OnEnable() {}
            virtual void OnDisable() {}

            virtual void OnActiveChanged();

        private:
            bool m_isExistence;
            bool m_isActive;
        };
    }  // namespace Core
}  // namespace Game