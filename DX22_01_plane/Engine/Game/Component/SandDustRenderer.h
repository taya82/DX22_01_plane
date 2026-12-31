#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>

#include "Engine/Common/TypeInfoMacro.h"
#include "Renderer.h"

namespace Graphics::Assets
{
    class Texture;
}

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
            void Draw(const System::Scene::RenderCamera& camera) override;

            // 空中配置の落下演出では、離地を待たずに最初の滞空時間を測る。
            void BeginInitialFall()
            {
                m_airborneTime = 0.0f;
            }

            void ResetWheelHistory();

            [[nodiscard]] bool IsRenderEnabled() const override
            {
                return !m_particles.empty() && !m_materials.empty() && Renderer::IsRenderEnabled();
            }

            [[nodiscard]] bool IsLaunchBurst() const
            {
                return m_launchBurst;
            }

            [[nodiscard]] bool IsLandingBurst() const
            {
                return m_landingBurst;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] System::Scene::RenderLayer GetRenderLayer() const override
            {
                return Core::ToRenderLayer(Core::Layer::WORLD_EFFECT);
            }

        public:
            // --- セッター ---

            void SetDustTexture(std::shared_ptr<const Graphics::Assets::Texture> texture);

            void SetOwnerCar(my::observer_ptr<Game::Object::Car> car);

        protected:
            void OnAwake() override;
            void OnDisable() override;

        private:
            static constexpr float DUST_START_SPEED  = 1.0f;           // 砂埃が舞い始める車速 [m/s]
            static constexpr float DUST_FULL_SPEED   = 240.0f / 3.6f;  // 速度計の上限で発生量と粒径が最大になる [m/s]
            static constexpr float DUST_MAX_RATE     = 48.0f;          // 1輪あたりの最大発生数 [個/s]
            static constexpr int MAX_PARTICLES       = 256;            // VS_SandDustの定数バッファに収まる粒子数
            static constexpr std::size_t WHEEL_COUNT = 4;              // 車輪の数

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
                bool expandsFromContact = false;  // 着地・発進時は接地点から素早く膨らむ。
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
            std::shared_ptr<Graphics::Assets::Material> m_dustMaterial;
            std::array<WheelEmission, WHEEL_COUNT> m_wheels;
            std::optional<float> m_airborneTime;  // 計測中の滞空時間 [s]。未設定なら離地待ち。
            std::optional<float> m_previousSpeed;  // 直前の接地ステップの車速 [m/s]
            float m_launchAcceleration = 0.0f;     // 路面の細かな振動を除いた加速度 [m/s²]
            float m_launchTimeLeft     = 0.0f;     // 発進砂煙を追加する残り時間 [s]
            bool m_launchArmed         = true;     // 次の急加速で噴き上げられるか
            bool m_launchBurst         = false;    // 今回の固定更新で発進砂煙を噴き上げたか
            bool m_landingBurst        = false;    // 今回の固定更新で着地したか
            std::vector<Particle> m_particles;

        private:
            void EmitFromWheels();
            void EmitLaunchDust(const DirectX::SimpleMath::Vector3& position,
                                const DirectX::SimpleMath::Vector3& normal,
                                const DirectX::SimpleMath::Vector3& driveDirection,
                                int count);
            void EmitLandingDust(const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Vector3& normal, float airborneTime);
            void Emit(const DirectX::SimpleMath::Vector3& position,
                      const DirectX::SimpleMath::Vector3& normal,
                      const DirectX::SimpleMath::Vector3& motion,
                      float strength);

            void ResetLaunchDust();
            int UpdateLaunchDustCount(float speed, bool isDriving, bool isWheelSpinning);
        };
    }  // namespace Component
}  // namespace Game
