#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>
#include <string>

#include "GameObject.h"

namespace Game
{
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
            void FixedUpdate() override;
            void LateUpdate() override;

        public:
            // --- セッター ---

            void SetTarget(my::observer_ptr<const Car> car)
            {
                m_pCar = car;
                m_sway = {};
            }

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            // 画面右・下を正とし、変位は基準解像度で保持する。
            struct Sway
            {
                DirectX::SimpleMath::Vector2 acceleration;  // 平滑化した左右・上下加速度 [m/s²]
                DirectX::SimpleMath::Vector2 offset;        // 旋回・起伏による変位 [px]
                DirectX::SimpleMath::Vector2 impact;        // 衝撃直後の変位 [px]
                float impactRemaining = 0.0f;               // 余震の残り時間 [秒]
            };

        private:
            my::observer_ptr<const Car> m_pCar;
            std::string m_panelName;
            int m_speedKmh = 0;
            float m_arcKmh = 0.0f;
            bool m_reverse = false;
            Sway m_sway;

        private:
            [[nodiscard]] DirectX::SimpleMath::Vector2 CalculateOffset() const;
            void DrawImGui() const;
        };
    }  // namespace Object
}  // namespace Game
