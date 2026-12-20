#pragma once

#include "Engine/System/Input/InputManager.h"

namespace API
{
    /// <summary>
    /// インプットマネージャーにアクセスするAPI
    /// </summary>
    System::Input::InputManager& Input();
}  // namespace API