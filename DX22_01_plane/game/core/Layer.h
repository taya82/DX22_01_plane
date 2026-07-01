#pragma once

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// シーン内のレイヤーを表す列挙型
        /// </summary>
        enum class Layer
        {
            DEFAULT,
            WORLD_OBJECT,
            UI,
            SYSTEM,

            LAYER_MAX,
        };
    }  // namespace Core
}  // namespace Game