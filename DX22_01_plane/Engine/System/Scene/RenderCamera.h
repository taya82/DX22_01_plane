#pragma once

#include <my/observer_ptr.h>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
#include "ISceneRender.h"
#include "RenderLayer.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// カメラ機能を持つオブジェクトの登録を管理する基底クラス
        /// </summary>
        class RenderCamera : public ISceneRender
        {
        public:
            explicit RenderCamera(my::observer_ptr<Scene> scene);
            virtual ~RenderCamera();

            [[nodiscard]] RenderType GetRenderType() const final
            {
                return RenderType::Camera;
            }

            [[nodiscard]] virtual bool IsTargetsRenderLayer(RenderLayerId layer) const = 0;

            virtual void Adapt()                                                      = 0;
            [[nodiscard]] virtual bool Intersects(const Common::Math::Bounds& bounds) const = 0;

            [[nodiscard]] virtual Common::Math::Vector3 GetShadowFocus() const = 0;

            // ブルームは描画後に光をにじませるカメラだけで有効にする。
            [[nodiscard]] virtual bool IsBloomEnabled() const
            {
                return false;
            }

            // 放射方向にサンプリングする距離の割合。0 で速度によるブラーを無効にする。
            void SetRadialBlurWidth(float width)
            {
                m_radialBlurWidth = width;
            }
            [[nodiscard]] float GetRadialBlurWidth() const
            {
                return m_radialBlurWidth;
            }

        private:
            // 登録先は生存中に変えない。Sceneより先に破棄する。
            my::observer_ptr<const Scene> m_registeredScene;
            float m_radialBlurWidth;
        };
    }  // namespace Scene
}  // namespace System
