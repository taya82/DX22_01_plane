#pragma once

#include "CheckPoint.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 最終ゲート。チェックポイントと同じ開口部にチェッカー模様を表示する
        /// </summary>
        class Goal : public CheckPoint
        {
            TYPE_INFO(Goal, &CheckPoint::s_typeInfo);

        public:
            using CheckPoint::CheckPoint;

        protected:
            // --- ゲッター ---

            const char* GetShaderEntry() const override
            {
                return "GoalMain";
            }

            DirectX::SimpleMath::Color GetHighlightColor() const override
            {
                return {1.0f, 0.82f, 0.28f, 1.0f};
            }
        };
    }  // namespace Object
}  // namespace Game
