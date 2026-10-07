#pragma once

#include <DirectXCollision.h>
#include <my/observer_ptr.h>

#include "RenderLayer.h"
#include "ISceneRender.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// 描画機能を持つオブジェクトの登録を管理する基底クラス
        /// </summary>
        class Renderable : public ISceneRender
        {
        public:
            explicit Renderable(my::observer_ptr<Scene> scene);
            virtual ~Renderable();

            [[nodiscard]] RenderType GetRenderType() const final
            {
                return RenderType::Renderable;
            }

            [[nodiscard]] virtual RenderLayer GetRenderLayer() const           = 0;
            [[nodiscard]] virtual DirectX::BoundingBox GetRenderBounds() const = 0;

            virtual void Draw() = 0;
        private:
            // 登録先は生存中に変えない。Sceneより先に破棄する。
            my::observer_ptr<const Scene> m_registeredScene;
        };
    }  // namespace Scene
}  // namespace System
