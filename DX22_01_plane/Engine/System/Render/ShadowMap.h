#pragma once

#include <SimpleMath.h>

namespace System
{
    namespace Render
    {
        bool BeginShadowMap(const DirectX::SimpleMath::Vector3& focus);
        void DrawShadowBox(const DirectX::SimpleMath::Matrix& world);
        void EndShadowMap();
        void DisableShadowMap();
        void FinalizeShadowMap();
    }  // namespace Render
}  // namespace System
