//インクルード=================================================
#include "StaticCar.h"

#include "Engine/Game/Component/Rigidbody.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// Z軸方向の移動を凍結
        /// </summary>
        void StaticCar::OnAwake()
        {
            Car::OnAwake();

            auto rigidbody = FindComponent<Component::Rigidbody>();
            rigidbody->AddConstraints(Component::RigidbodyConstraints::FreezePositionX);
            rigidbody->AddConstraints(Component::RigidbodyConstraints::FreezePositionZ);
        }

        /// <summary>
        /// 操作入力を読み取らず、所有コンポーネントだけを更新する。
        /// </summary>
        void StaticCar::Update()
        {
            GameObject::Update();
        }
    }  // namespace Object
}  // namespace Game
