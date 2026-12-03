#pragma once

#include "Engine/System/Physics/PhysicsManager.h"

namespace API
{
    /// <summary>
    /// フィジックスマネージャーにアクセスするAPI
    /// </summary>
    System::Physics::PhysicsManager& Physics();
}  // namespace API