#pragma once

#include <DirectXCollision.h>

#include "RenderLayer.h"
#include "ISceneRender.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// カメラ機能を持つオブジェクトのインターフェース
        /// </summary>
        class IRenderCamera : public ISceneRender
        {
        public:
            virtual ~IRenderCamera() = default;

            [[nodiscard]] RenderType GetRenderType() const final
            {
                return RenderType::Camera;
            }

            [[nodiscard]] virtual bool IsTargetsRenderLayer(RenderLayerId layer) const = 0;

            virtual void Adapt() = 0;
            [[nodiscard]] virtual bool Intersects(const DirectX::BoundingBox& bounds) const = 0;
        };
    }  // namespace Scene
}  // namespace System
