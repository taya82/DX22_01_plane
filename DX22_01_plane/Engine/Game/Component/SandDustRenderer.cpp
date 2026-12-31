//インクルード=================================================
#include "SandDustRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/Texture.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Debug/Profiler.h"
#include "Engine/System/Render/Device.h"
#include "Engine/Utility/Timer.h"

// API
#include "Engine/API/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        SandDustRenderer::SandDustRenderer(Game::Object::GameObject& owner) :
            Renderer(owner)
        {
#if defined(ENABLE_PROFILER)
            SetGPUProfilePass(System::Debug::Profiler::GPU::SandDust);
#endif
        }

        /// <summary>
        /// 砂埃の描画状態とマテリアルを設定する
        /// </summary>
        void SandDustRenderer::OnAwake()
        {
            Renderer::OnAwake();

            m_renderSettings.depthReadOnly = true;

            // 粒子はワールド座標に残るため、所有者の原点でカリングしない。
            SetFrustumCullingEnabled(false);
            m_particles.reserve(MAX_PARTICLES);

            Graphics::Assets::Material::Data data {};
            data.diffuse = DSMath::Color(0.87f, 0.73f, 0.53f, 1.0f);

            auto material = std::make_shared<Graphics::Assets::Material>();
            if (material->Create(data))
            {
                m_dustMaterial = std::move(material);
            }
        }

        /// <summary>
        /// 砂埃のマテリアルにテクスチャを設定する
        /// </summary>
        /// <param name="texture">ロード済みの砂埃テクスチャ。nullptr で描画を解除する。</param>
        void SandDustRenderer::SetDustTexture(std::shared_ptr<const Graphics::Assets::Texture> texture)
        {
            if (!m_dustMaterial)
            {
                return;
            }

            m_dustMaterial->SetTextureName(texture ? texture->GetName() : "");
            m_dustMaterial->SetTexture(std::move(texture));
            if (m_dustMaterial->IsTextureEnable())
            {
                SetMaterials({m_dustMaterial});
            }
            else
            {
                SetMaterials({});
            }
        }

        /// <summary>
        /// 描画できる粒子数の範囲内で砂埃を追加する。
        /// </summary>
        /// <param name="particle">発生時の粒子の状態</param>
        void SandDustRenderer::AddParticle(const Particle& particle)
        {
            if (CanAddParticle())
            {
                m_particles.emplace_back(particle);
            }
        }

        /// <summary>
        /// 再開時に以前の粒子が表示されないようにする。
        /// </summary>
        void SandDustRenderer::OnDisable()
        {
            m_particles.clear();
        }

        /// <summary>
        /// 砂埃を移動し、寿命を迎えた粒子を取り除く。
        /// </summary>
        void SandDustRenderer::FixedUpdate()
        {
            constexpr float DT = Utility::Timer::FIXED_DELTA_TIME;
            for (auto& particle : m_particles)
            {
                particle.age += DT;
                particle.position += particle.velocity * DT;
                particle.velocity *= 1.0f - 0.8f * DT;
            }

            std::erase_if(m_particles,
                          [](const Particle& particle)
                          {
                              return particle.age >= particle.lifetime;
                          });
        }

        /// <summary>
        /// 各粒子の大きさと透明度を更新し、カメラを向く板をまとめて描画する
        /// </summary>
        void SandDustRenderer::Draw(const System::Scene::RenderCamera&)
        {
            PROFILE_COUNT(dust += static_cast<unsigned>(m_particles.size()));
            if (m_particles.empty() || m_materials.empty())
            {
                return;
            }

            // VS_SandDustと同じ順序で、中心・半径と回転角・不透明度を渡す。
            struct Instance
            {
                DSMath::Vector4 centreRadius;
                DSMath::Vector4 angleOpacity;
            };
            std::array<Instance, MAX_PARTICLES> instances {};
            for (std::size_t i = 0; i < m_particles.size(); ++i)
            {
                const auto& particle = m_particles[i];
                const auto& centre   = particle.position;
                const float age      = particle.age / particle.lifetime;
                float radius         = particle.radius * (1.0f + 2.4f * age);
                float fadeIn         = (std::min)(age * 12.0f, 1.0f);
                if (particle.expandsFromContact)
                {
                    // 接地点で見える最初のひと粒から、飛び出す間に砂煙の大きさまで広げる。
                    constexpr float INITIAL_RADIUS = 0.10f;  // [m]
                    constexpr float EXPANSION_TIME = 0.12f;  // [s]
                    radius                         = std::lerp(INITIAL_RADIUS, radius, (std::min)(particle.age / EXPANSION_TIME, 1.0f));
                    fadeIn                         = 1.0f;
                }
                const float opacity = 0.62f * fadeIn * (1.0f - age) * (1.0f - age);
                instances[i]        = {{centre.x, centre.y, centre.z, radius}, {particle.angle, opacity, 0.0f, 0.0f}};
            }

            const System::Render::RenderStateScope renderStateScope(m_renderSettings);
            Graphics::Resources::BufferWriter::WriteBuffer("SandDustBuffer", instances);
            for (const auto& shader : m_shaders)
            {
                API::Shader().Bind(shader);
            }
            m_materials.front()->Bind();

            const auto context = System::Render::GetDeviceContext();
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
            PROFILE_COUNT(draws++);
            context->DrawInstanced(4, static_cast<UINT>(m_particles.size()), 0, 0);
        }
    }  // namespace Component
}  // namespace Game
