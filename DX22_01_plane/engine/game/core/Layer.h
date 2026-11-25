#pragma once

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// シーン内のレイヤー。列挙順をコンテナの更新順と描画順に使用する
        /// </summary>
        enum class Layer
        {
            DEFAULT,
            SYSTEM,
            BACKGROUND,
            WORLD_OBJECT,
            WORLD_EFFECT,
            UI,

            LAYER_MAX,
        };
    }  // namespace Core
}  // namespace Game
