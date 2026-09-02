//インクルード=================================================
#include "PhysicsManagerAPI.h"

/// <summary>
/// フィジックスマネージャーにアクセスするAPI
/// </summary>
/// <returns>フィジックスマネージャーのインスタンスへの参照</returns>
Game::Physics::PhysicsManager& API::Physics()
{
    return Game::Physics::PhysicsManager::GetInstance();
}