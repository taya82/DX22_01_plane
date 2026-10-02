#pragma once

#include "Layer.h"
#include "engine/system/scene/RenderLayer.h"

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// ゲームのレイヤーをSystem向けのIDと描画順に変換する
        /// </summary>
        /// <param name="layer">変換するゲームのレイヤー</param>
        /// <returns>変換後のSystem向けのレンダーレイヤー</returns>
        [[nodiscard]] inline System::Scene::RenderLayer ToRenderLayer(Layer layer)
        {
            const auto id   = static_cast<System::Scene::RenderLayerId>(layer);
            const int order = layer == Layer::UI ? static_cast<int>(Layer::LAYER_MAX) : static_cast<int>(layer);
            return {id, order};
        }
    }
}
