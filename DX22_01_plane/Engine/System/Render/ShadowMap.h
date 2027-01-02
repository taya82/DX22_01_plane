#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace System
{
    namespace Render
    {
        bool BeginShadowMap(const Common::Math::Vector3& focus);
        void DrawShadowBox(const Common::Math::Matrix& world);
        void EndShadowMap();
        void DisableShadowMap();
        void FinalizeShadowMap();
    }  // namespace Render
}  // namespace System
