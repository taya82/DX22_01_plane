#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <my/observer_ptr.h>
#include <optional>

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Math/CarSteering.h"

namespace Game
{
    namespace Object
    {
        class Car;
    }  // namespace Object

    namespace Component
    {
        class DesertRenderer;
        class Rigidbody;

        /// <summary>
        /// 車輪の接地を追跡し、砂地を通った区間にタイヤ跡を刻む。
        /// </summary>
        class TireTrackEmitter : public CarComponent
        {
            TYPE_INFO(TireTrackEmitter, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            void FixedUpdate() override;
            void OnVehicleReset() override;

        public:
            // --- セッター ---

            void SetOwnerCar(my::observer_ptr<Game::Object::Car> car)
            {
                m_pCar = car;
            }

            void SetSurface(my::observer_ptr<DesertRenderer> surface);

        protected:
            void OnDisable() override;

        private:
            static constexpr std::size_t WHEEL_COUNT = Math::CarSteering::WHEEL_COUNT;

        private:
            /// <summary>
            /// 連続して接地している1輪分の記録。トレッドの位相は次の固定更新へ引き継ぐ。
            /// </summary>
            struct WheelTrail
            {
                std::optional<DirectX::SimpleMath::Vector2> previous;
                float treadPhase = 0.0f;
            };

        private:
            my::observer_ptr<Game::Object::Car> m_pCar;
            my::observer_ptr<DesertRenderer> m_pSurface;
            my::observer_ptr<Rigidbody> m_pGroundBody;

            std::array<WheelTrail, WHEEL_COUNT> m_trails {};
        };
    }  // namespace Component
}  // namespace Game
