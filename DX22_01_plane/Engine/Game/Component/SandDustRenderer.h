#pragma once

#include <array>
#include <optional>
#include <vector>

#include "Renderer.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class Car;
    }

    namespace Component
    {
        class Rigidbody;

        /// <summary>
        /// タイヤが巻き上げた砂埃をワールド座標で更新し、半透明の板として描画する。
        /// </summary>
        class SandDustRenderer : public Renderer
        {
            TYPE_INFO(SandDustRenderer, &Renderer::s_typeInfo);

        public:
            SandDustRenderer(Game::Object::GameObject& owner, my::observer_ptr<Rigidbody> groundBody);

            void FixedUpdate() override;
            void Draw() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] System::Scene::RenderLayer GetRenderLayer() const override
            {
                return Core::ToRenderLayer(Core::Layer::WORLD_EFFECT);
            }

        public:
            // --- セッター ---

            void SetOwnerCar(my::observer_ptr<Game::Object::Car> car)
            {
                m_pCar = car;
            }

        protected:
            void OnAwake() override;
            void OnDisable() override;

        private:
            static constexpr float DUST_START_SPEED  = 1.0f;   // 砂埃が舞い始める車速 [m/s]
            static constexpr float DUST_FULL_SPEED   = 240.0f / 3.6f;  // 速度計の上限で発生量と粒径が最大になる [m/s]
            static constexpr float DUST_MAX_RATE     = 48.0f;  // 1輪あたりの最大発生数 [個/s]
            static constexpr int MAX_PARTICLES       = 256;    // VS_SandDustの定数バッファに収まる粒子数
            static constexpr std::size_t WHEEL_COUNT = 4;      // 車輪の数

        private:
            /// <summary>
            /// 砂埃1個の移動と、膨らんで消えるまでの状態を保持する。
            /// </summary>
            struct Particle
            {
                DirectX::SimpleMath::Vector3 position;
                DirectX::SimpleMath::Vector3 velocity;
                float age;
                float lifetime;
                float radius;
                float angle;
            };

            /// <summary>
            /// 車輪ごとの砂埃発生情報を保持する
            /// </summary>
            struct WheelEmission
            {
                std::optional<DirectX::SimpleMath::Vector3> previous;  // 直前の接地中心
                float remainder = 0.0f;                                // 次の固定更新へ繰り越す発生量
            };

        private:
            my::observer_ptr<Game::Object::Car> m_pCar;
            my::observer_ptr<Rigidbody> m_pGroundBody;
            std::array<WheelEmission, WHEEL_COUNT> m_wheels;
            std::vector<Particle> m_particles;

        private:
            void EmitFromWheels();
            void Emit(const DirectX::SimpleMath::Vector3& position,
                      const DirectX::SimpleMath::Vector3& normal,
                      const DirectX::SimpleMath::Vector3& motion,
                      float strength);
        };
    }  // namespace Component
}  // namespace Game
