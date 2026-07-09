#pragma once

#include "engine/game/scene/SceneManager.h"

namespace API
{
    /// <summary>
    /// シーンマネージャーにアクセスするAPI
    /// </summary>
    Game::Scene::SceneManager& Scene();
}  // namespace API