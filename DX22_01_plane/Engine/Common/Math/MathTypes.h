#pragma once

#include <SimpleMath.h>

namespace Common
{
    namespace Math
    {
        // 数学型の定義
        using Vector2    = DirectX::SimpleMath::Vector2;
        using Vector3    = DirectX::SimpleMath::Vector3;
        using Vector4    = DirectX::SimpleMath::Vector4;
        using Matrix     = DirectX::SimpleMath::Matrix;
        using Quaternion = DirectX::SimpleMath::Quaternion;
        using Color      = DirectX::SimpleMath::Color;
        using Rectangle  = DirectX::SimpleMath::Rectangle;
    }  // namespace Math
}  // namespace Common
