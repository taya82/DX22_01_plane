#pragma once

#include "MainCamera.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 通常の追従カメラに、スタートとゴールのカットを加える
        /// </summary>
        class TimeAttackCamera : public MainCamera
        {
            TYPE_INFO(TimeAttackCamera, &MainCamera::s_typeInfo);

        public:
            using MainCamera::MainCamera;

            void LateUpdate() override;

        public:
            // --- セッター ---

            void SetStartProgress(float progress);

            void SetFinishTime(float seconds);

        private:
            float m_startProgress = 0.0f;
            float m_finishTime    = -1.0f;
            float m_finishYaw     = 0.0f;
            DirectX::SimpleMath::Vector3 m_tracksidePosition;
        };
    }  // namespace Object
}  // namespace Game
