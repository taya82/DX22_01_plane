//インクルード=================================================
#include "Renderer.h"

// API
#include "engine/api/SceneManagerAPI.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// シーンの描画を行う
        /// </summary>
        void Render()
        {
            API::Scene().Draw();
        }
    }  // namespace Scene
}  // namespace System