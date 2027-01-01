#pragma once

#include <my/observer_ptr.h>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class Car;
        class TitleCar;
    }  // namespace Object

    namespace Component
    {
        class SandDustEmitter;

        /// <summary>
        /// 車速や接地状態に合わせて走行音、空転音、発進・着地音を制御するコンポーネント
        /// </summary>
        class CarAudio : public Component
        {
            TYPE_INFO(CarAudio, &Component::s_typeInfo);

        public:
            using Component::Component;

            void FixedUpdate() override;

            void StartDrivingSounds();
            void FadeOutDrivingSounds(float seconds);
            static void MuteDrivingSounds();
            void ResetDrivingSounds();

        protected:
            void OnAwake() override;
            void OnDisable() override;

        private:
            my::observer_ptr<const Game::Object::Car> m_pCar;
            my::observer_ptr<const Game::Object::TitleCar> m_pTitleCar;
            my::observer_ptr<SandDustEmitter> m_pDust;

            // 走行音
            bool m_drivingSoundsActive   = false;
            bool m_wheelspinSoundPlaying = false;
            float m_engineSpeedRatio     = 0.0f;
            float m_launchSoundCooldown  = 0.0f;

        private:
            void UpdateDrivingSounds(float deltaTime, bool spinning);
            void UpdateDustSounds(float deltaTime);
            void SetWheelspinSound(bool playing);
        };
    }  // namespace Component
}  // namespace Game
