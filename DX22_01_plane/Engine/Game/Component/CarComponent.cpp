//インクルード=================================================
#include "CarComponent.h"

#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/TitleCar.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            /// <summary>
            /// 所有者が指定した車両型に該当する場合だけ、その型の参照を返す。
            /// </summary>
            template<typename T>
            [[nodiscard]] const T* GetOwnerAs(const Game::Object::GameObject& owner)
            {
                return owner.GetTypeInfo().is_derived_from(T::s_typeInfo) ? static_cast<const T*>(&owner) : nullptr;
            }
        }  // namespace

        /// <summary>
        /// 所有車両への参照を取得し、タイトル車両の場合は演出用の参照も保持する。
        /// </summary>
        /// <param name="owner">このコンポーネントを所有するオブジェクト</param>
        CarComponent::CarComponent(Game::Object::GameObject& owner) :
            Component(owner),
            m_pCar(GetOwnerAs<Game::Object::Car>(owner)),
            m_pTitleCar(GetOwnerAs<Game::Object::TitleCar>(owner))
        {}
    }  // namespace Component
}  // namespace Game
