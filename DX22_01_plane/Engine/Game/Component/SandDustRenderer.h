#pragma once

#include <SimpleMath.h>
#include <memory>
#include <vector>

#include "Engine/Common/TypeInfoMacro.h"
#include "Renderer.h"

namespace Graphics::Assets
{
    class Texture;
}

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 砂埃の粒子をワールド座標で更新し、半透明の板として描画する。
        /// </summary>
        class SandDustRenderer : public Renderer
        {
            TYPE_INFO(SandDustRenderer, &Renderer::s_typeInfo);

        public:
            /// <summary>
            /// 砂埃1個の移動と、膨らんで消えるまでの状態を保持する。
            /// </summary>
            struct Particle
            {
                DirectX::SimpleMath::Vector3 position;
                DirectX::SimpleMath::Vector3 velocity;
                float age = 0.0f;
                float lifetime;
                float radius;
                float angle;
                bool expandsFromContact = false;  // 着地・発進時は接地点から素早く膨らむ。
            };

        public:
            explicit SandDustRenderer(Game::Object::GameObject& owner);

            void FixedUpdate() override;
            void Draw(const System::Scene::RenderCamera& camera) override;

            void AddParticle(const Particle& particle);

            [[nodiscard]] bool IsRenderEnabled() const override
            {
                return !m_particles.empty() && HasDustMaterial() && Renderer::IsRenderEnabled();
            }

            [[nodiscard]] bool HasDustMaterial() const
            {
                return !m_materials.empty();
            }

            [[nodiscard]] bool CanAddParticle() const
            {
                return HasDustMaterial() && m_particles.size() < MAX_PARTICLES;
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

        protected:
            void OnAwake() override;
            void OnDisable() override;

        private:
            static constexpr int MAX_PARTICLES = 256;  // VS_SandDustの定数バッファに収まる粒子数

        private:
            std::shared_ptr<Graphics::Assets::Material> m_dustMaterial;
            std::vector<Particle> m_particles;
        };
    }  // namespace Component
}  // namespace Game
