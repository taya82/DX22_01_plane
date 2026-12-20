//インクルード=================================================
#include "PhysicsManagerAPI.h"

/// <summary>
/// フィジックスマネージャーにアクセスするAPI
/// </summary>
/// <returns>フィジックスマネージャーのインスタンスへの参照</returns>
System::Physics::PhysicsManager& API::Physics()
{
    return System::Physics::PhysicsManager::GetInstance();
}