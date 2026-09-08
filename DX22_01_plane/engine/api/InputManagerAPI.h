#pragma once

#include "engine/system/Input/InputManager.h"

namespace API
{
    /// <summary>
    /// インプットマネージャーにアクセスするAPI
    /// </summary>
    System::Input::InputManager& Input();
}  // namespace API