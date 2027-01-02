#pragma once

#include "Engine/Common/Math/MathTypes.h"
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
            /// <summary>
            /// カウントダウン中に見せるカメラの動き
            /// </summary>
            enum class StartShot
            {
                Overview,    // 車の斜め上から追従位置へ降りる
                WheelSide,   // 前輪の横から車体に沿って後方へ移る
                DuneFlyback  // 砂丘を見渡しながらコース上空から車へ引く
            };

            TimeAttackCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, StartShot startShot = StartShot::Overview);

            void LateUpdate() override;

        public:
            // --- セッター ---

            void SetStartProgress(float progress);

            void SetFinishTime(float seconds);

        protected:
            // --- ゲッター ---

            [[nodiscard]] bool IsManualViewEnabled() const override
            {
                return m_startProgress >= 1.0f;
            }

        private:
            void UpdateStartShot(const Component::Transform& car, Component::PerspectiveCamera& camera);

        private:
            StartShot m_startShot;
            float m_startProgress = 0.0f;
            float m_finishTime    = -1.0f;
            float m_finishYaw     = 0.0f;
            Common::Math::Vector3 m_tracksidePosition;
        };
    }  // namespace Object
}  // namespace Game
