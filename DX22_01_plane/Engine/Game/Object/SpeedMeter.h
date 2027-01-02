#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "Engine/Common/Math/MathTypes.h"
#include "GameObject.h"

namespace Game
{
    namespace Component
    {
        class CarShake;
    }  // namespace Component

    namespace Object
    {
        class Car;

        /// <summary>
        /// 走行中の車速と駆動方向を画面右下に表示する
        /// </summary>
        class SpeedMeter : public GameObject
        {
            TYPE_INFO(SpeedMeter, &GameObject::s_typeInfo);

        public:
            using GameObject::GameObject;
            void LateUpdate() override;

        public:
            // --- セッター ---

            void SetTarget(my::observer_ptr<const Car> car);

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            my::observer_ptr<const Car> m_pCar;
            my::observer_ptr<const Component::CarShake> m_pCarShake;
            std::string m_panelName;
            int m_speedKmh = 0;
            float m_arcKmh = 0.0f;
            bool m_reverse = false;

        private:
            [[nodiscard]] Common::Math::Vector2 CalculateOffset() const;
            void DrawImGui() const;
        };
    }  // namespace Object
}  // namespace Game
