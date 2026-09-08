#pragma once

#include "engine/system/physics/PhysicsManager.h"

namespace API
{
    /// <summary>
    /// フィジックスマネージャーにアクセスするAPI
    /// </summary>
    System::Physics::PhysicsManager& Physics();
}  // namespace API