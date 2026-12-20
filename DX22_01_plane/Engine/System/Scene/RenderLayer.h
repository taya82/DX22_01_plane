#pragma once

#include <cstdint>

namespace System
{
    namespace Scene
    {
        // IDの意味と描画順は利用側が決める。Systemはゲーム固有のレイヤーを知らない。
        using RenderLayerId = std::uint32_t;

        /// <summary>
        /// レンダーレイヤーを表す構造体
        /// </summary>
        struct RenderLayer
        {
            RenderLayerId id;
            int order;
        };
    }  // namespace Scene
}  // namespace System
