//インクルード=================================================
#include "StaticCar.h"

#include "Engine/Game/Component/Rigidbody.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// X軸とZ軸方向の移動を凍結
        /// </summary>
        void StaticCar::OnAwake()
        {
            Car::OnAwake();

            auto rigidbody = FindComponent<Component::Rigidbody>();
            rigidbody->AddConstraints(Component::RigidbodyConstraints::FreezePositionX);
            rigidbody->AddConstraints(Component::RigidbodyConstraints::FreezePositionZ);

            SetControlsEnabled(false);
        }
    }  // namespace Object
}  // namespace Game
