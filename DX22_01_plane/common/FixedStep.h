#pragma once

namespace Common
{
    int CalculateFixedUpdateCount(float deltaTime, float fixedDeltaTime, int maxSteps, float& accumulator);
}  // namespace Common