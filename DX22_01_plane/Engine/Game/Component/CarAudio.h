#pragma once

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class Car;
    }  // namespace Object

    namespace Component
    {
        /// <summary>
        /// 車速や接地状態に合わせて走行音と発進・着地音を制御するコンポーネント
        /// </summary>
        class CarAudio : public Component
        {
            TYPE_INFO(CarAudio, &Component::s_typeInfo);

        public:
            using Component::Component;

            void StartDrivingSounds();
            void FadeOutDrivingSounds(float seconds);
            static void MuteDrivingSounds();
            void ResetDrivingSounds();
            void UpdateDrivingSounds(const Game::Object::Car& car, float deltaTime, bool useLaunchDust);

            void ResetLaunchSoundCooldown()
            {
                m_launchSoundCooldown = 0.0f;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] bool AreDrivingSoundsActive() const
            {
                return m_drivingSoundsActive;
            }

        private:
            // 走行音
            bool m_drivingSoundsActive  = false;
            float m_engineSpeedRatio    = 0.0f;
            float m_launchSoundCooldown = 0.0f;
        };
    }  // namespace Component
}  // namespace Game
