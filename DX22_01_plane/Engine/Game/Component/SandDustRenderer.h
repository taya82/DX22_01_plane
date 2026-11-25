#pragma once

#include <vector>

#include "Renderer.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// タイヤが巻き上げた砂埃をワールド座標で更新し、半透明の板として描画する。
        /// </summary>
        class SandDustRenderer final : public Renderer
        {
            TYPE_INFO(SandDustRenderer, &Renderer::s_typeInfo);

        public:
            explicit SandDustRenderer(Game::Object::GameObject& owner);

            void FixedUpdate() override;
            void Draw() override;

            void Emit(const DirectX::SimpleMath::Vector3& position,
                      const DirectX::SimpleMath::Vector3& normal,
                      const DirectX::SimpleMath::Vector3& motion,
                      float strength);

        public:
            // --- ゲッター ---

            [[nodiscard]] System::Scene::RenderLayer GetRenderLayer() const override
            {
                return Core::ToRenderLayer(Core::Layer::WORLD_EFFECT);
            }

        protected:
            void OnAwake() override;

        private:
            static constexpr int MAX_PARTICLES = 256;  // VS_SandDustの定数バッファに収まる粒子数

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

        private:
            std::vector<Particle> m_particles;
        };
    }  // namespace Component
}  // namespace Game
