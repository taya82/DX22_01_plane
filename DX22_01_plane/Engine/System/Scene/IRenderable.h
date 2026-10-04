#pragma once

#include <DirectXCollision.h>

#include "RenderLayer.h"
#include "ISceneRender.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// 描画機能を持つオブジェクトのインターフェース
        /// </summary>
        class IRenderable : public ISceneRender
        {
        public:
            virtual ~IRenderable() = default;

            [[nodiscard]] RenderType GetRenderType() const final
            {
                return RenderType::Renderable;
            }

            [[nodiscard]] virtual RenderLayer GetRenderLayer() const           = 0;
            [[nodiscard]] virtual DirectX::BoundingBox GetRenderBounds() const = 0;

            virtual void Draw() = 0;
        };
    }  // namespace Scene
}  // namespace System
