#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "ISceneRender.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        struct DirectionalLightData
        {
            int enable = 0;
            int padding[3] {};
            DirectX::SimpleMath::Vector4 direction {0.5f, -1.0f, 0.3f, 0.0f};
            DirectX::SimpleMath::Color diffuse {1.5f, 1.5f, 1.5f, 1.0f};
            DirectX::SimpleMath::Color ambient {0.2f, 0.15f, 0.25f, 1.0f};
        };

        class RenderLight : public ISceneRender
        {
        public:
            explicit RenderLight(my::observer_ptr<Scene> scene);
            ~RenderLight();

            RenderType GetRenderType() const final
            {
                return RenderType::Light;
            }

            virtual DirectionalLightData GetLightData() const = 0;

        private:
            my::observer_ptr<const Scene> m_registeredScene;
        };
    }  // namespace Scene
}  // namespace System
