#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <span>
#include <vector>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/Particle.h"
#include "Engine/Game/Data/ParticleEffect.h"
#include "Engine/System/Debug/Profiler.h"
#include "Renderer.h"

namespace Game
{
    namespace Component
    {
        class ParticleSystem;

        /// <summary>
        /// 粒子をカメラに向けた板として、同じ描画設定ごとにまとめて描画する。
        /// </summary>
        class ParticleRenderer : public Renderer
        {
            TYPE_INFO(ParticleRenderer, &Renderer::s_typeInfo);

        public:
            ParticleRenderer(Game::Object::GameObject& owner, my::observer_ptr<const ParticleSystem> system);

            [[nodiscard]] bool Prepare(const Data::ParticleRenderSettings& settings);
            void Draw(const System::Scene::RenderCamera& camera) override;
            [[nodiscard]] bool IsRenderEnabled() const override;

        public:
            // --- ゲッター ---

            /// <summary>
            /// 粒子の描画先を取得する。
            /// </summary>
            /// <returns>ワールド空間のエフェクト用描画レイヤー</returns>
            [[nodiscard]] System::Scene::RenderLayer GetRenderLayer() const override
            {
                return Core::ToRenderLayer(Core::Layer::WORLD_EFFECT);
            }

#if defined(ENABLE_PROFILER)

        public:
            // --- セッター ---

            /// <summary>
            /// 描画した粒子数の計測先を設定する。
            /// </summary>
            /// <param name="counter">描画した粒子数を加算するカウンターのID。Invalidで計測を解除する。</param>
            void SetParticleCounter(System::Debug::Profiler::CounterID counter)
            {
                m_particleCounter = counter;
            }
#endif

        protected:
            void OnAwake() override;

        private:
            /// <summary>
            /// 事前読み込みの終了後も描画に必要なリソースを保持する。
            /// </summary>
            struct Resources
            {
                Data::ParticleRenderSettings settings;
                std::shared_ptr<const Graphics::Assets::Shader> vertexShader;
                std::shared_ptr<const Graphics::Assets::Shader> pixelShader;
                std::shared_ptr<const Graphics::Assets::Material> material;
            };

        private:
            const my::observer_ptr<const ParticleSystem> m_pSystem;
            std::vector<Resources> m_resources;

#if defined(ENABLE_PROFILER)
            System::Debug::Profiler::CounterID m_particleCounter = System::Debug::Profiler::CounterID::Invalid;
#endif

        private:
            [[nodiscard]] my::observer_ptr<const Resources> FindResources(const Data::ParticleRenderSettings& settings) const;
            void DrawBatch(const Resources& resources, std::span<const Data::Particle> particles) const;
        };
    }  // namespace Component
}  // namespace Game
