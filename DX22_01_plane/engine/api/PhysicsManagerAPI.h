#pragma once

#include "engine/game/physics/PhysicsManager.h"

namespace API
{
    /// <summary>
    /// フィジックスマネージャーにアクセスするAPI
    /// </summary>
    Game::Physics::PhysicsManager& Physics();
}  // namespace API