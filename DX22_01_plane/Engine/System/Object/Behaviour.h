#pragma once

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/System/Object/Object.h"

namespace System
{
    namespace Object
    {
        /// <summary>
        /// 有効・無効状態を持つクラス
        /// </summary>
        class Behaviour : public System::Object::Object
        {
            TYPE_INFO(Behaviour, &System::Object::Object::s_typeInfo);

        public:
            explicit Behaviour(my::observer_ptr<System::Scene::Scene> scene = nullptr) :
                System::Object::Object(scene),
                m_isActive(false)
            {}
            virtual ~Behaviour() override = 0;

            virtual void Activation();
            virtual void Deactivation();

            /// <summary>
            /// このオブジェクト自身が有効かどうか
            /// </summary>
            /// <returns>有効であればtrue、無効であればfalseを返す</returns>
            [[nodiscard]] bool IsActive() const
            {
                return m_isActive;
            }

        protected:
            bool m_isActive;

        protected:
            virtual void OnEnable() {}
            virtual void OnDisable() {}
        };
    }  // namespace Object
}  // namespace System
