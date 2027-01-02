#pragma once

#include <my/observer_ptr.h>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/System/Debug/Profiler.h"
#include "ISceneRender.h"
#include "RenderLayer.h"

namespace System
{
    namespace Scene
    {
        class Scene;
        class RenderCamera;

        /// <summary>
        /// 描画機能を持つオブジェクトの登録を管理する基底クラス
        /// </summary>
        class Renderable : public ISceneRender
        {
        public:
            explicit Renderable(my::observer_ptr<Scene> scene);
            virtual ~Renderable();

            [[nodiscard]] virtual bool IsCastsShadows() const
            {
                return false;
            }

            [[nodiscard]] virtual bool IsFrustumCullingEnabled() const
            {
                return true;
            }

            [[nodiscard]] RenderType GetRenderType() const final
            {
                return RenderType::Renderable;
            }

            [[nodiscard]] virtual Common::Math::Matrix GetShadowProxyMatrix() const
            {
                return Common::Math::Matrix::Identity;
            }

            [[nodiscard]] virtual RenderLayer GetRenderLayer() const     = 0;
            [[nodiscard]] virtual Common::Math::Bounds GetRenderBounds() const = 0;

            virtual void Draw(const RenderCamera& camera) = 0;

#if defined(ENABLE_PROFILER)
            void SetGPUProfilePass(Debug::Profiler::GPU pass)
            {
                m_gpuProfilePass = pass;
            }

            [[nodiscard]] Debug::Profiler::GPU GetGPUProfilePass() const
            {
                return m_gpuProfilePass;
            }
#endif

        private:
            // 登録先は生存中に変えない。Sceneより先に破棄する。
            my::observer_ptr<const Scene> m_registeredScene;

#if defined(ENABLE_PROFILER)
            // 計測項目が指定されるまでは GPU の描画時間を計測しない。
            Debug::Profiler::GPU m_gpuProfilePass = Debug::Profiler::GPU::Invalid;
#endif
        };
    }  // namespace Scene
}  // namespace System
