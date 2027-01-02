#pragma once

#include <array>
#include <cstddef>
#include <my/observer_ptr.h>
#include <optional>

#include "CarComponent.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/WheelIndex.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class TireTrackSystem;

        /// <summary>
        /// 車輪の接地を追跡し、砂地を通った区間にタイヤ跡を刻む。
        /// </summary>
        class TireTrackWriter : public CarComponent
        {
            TYPE_INFO(TireTrackWriter, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            void FixedUpdate() override;
            void OnVehicleReset() override;

        public:
            // --- セッター ---

            void SetTrackSystem(my::observer_ptr<TireTrackSystem> trackSystem);

        protected:
            void OnDisable() override;

        private:
            static constexpr std::size_t WHEEL_COUNT = Data::WheelIndex::COUNT;

        private:
            /// <summary>
            /// 連続して接地している1輪分の記録。トレッドの位相は次の固定更新へ引き継ぐ。
            /// </summary>
            struct WheelTrail
            {
                std::optional<Common::Math::Vector2> previous;
                float treadPhase = 0.0f;
            };

        private:
            my::observer_ptr<TireTrackSystem> m_pTrackSystem;
            my::observer_ptr<Rigidbody> m_pGroundBody;

            std::array<WheelTrail, WHEEL_COUNT> m_trails {};
        };
    }  // namespace Component
}  // namespace Game
