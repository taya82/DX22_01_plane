//インクルード=================================================
#include "SandDustRenderer.h"

#include <algorithm>
#include <array>

#include "engine/BufferWriter.h"
#include "engine/Material.h"
#include "engine/ShaderType.h"
#include "engine/system/render/Device.h"
#include "engine/utility/RandomGenerator.h"
#include "engine/utility/Timer.h"

// API
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TextureManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">地形を所有するゲームオブジェクト</param>
        SandDustRenderer::SandDustRenderer(Game::Object::GameObject& owner) :
            Renderer(owner)
        {}

        /// <summary>
        /// 砂埃の描画状態とマテリアルを設定する
        /// </summary>
        void SandDustRenderer::OnAwake()
        {
            Renderer::OnAwake();

            m_renderSettings.depthReadOnly = true;

            // 粒子は接地点に残るため、地形オブジェクトの原点でカリングしない。
            SetFrustumCullingEnabled(false);
            m_particles.reserve(MAX_PARTICLES);

            const std::string textureName = "assets/texture/sand_dust.png";
            const auto texture            = API::Texture().Load(textureName);
            const auto vs                 = API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_SandDust.hlsl");
            const auto ps                 = API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_UnlitTexture.hlsl");
            if (!texture || !vs || !ps)
            {
                return;
            }

            Graphics::Assets::Material::Data data {};
            data.diffuse       = DSMath::Color(0.87f, 0.73f, 0.53f, 1.0f);
            data.textureEnable = TRUE;

            auto material = std::make_shared<Graphics::Assets::Material>();
            if (material->Create(data, {texture, textureName}))
            {
                SetMaterials({material});
                SetShader(vs);
                SetShader(ps);
            }
        }

        /// <summary>
        /// 砂埃を移動し、寿命を迎えた粒子を取り除く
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
        void SandDustRenderer::Draw()
        {
            if (m_particles.empty())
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
                const float radius   = particle.radius * (1.0f + 2.4f * age);
                const float fadeIn   = (std::min)(age * 12.0f, 1.0f);
                const float opacity  = 0.62f * fadeIn * (1.0f - age) * (1.0f - age);
                instances[i]         = {{centre.x, centre.y, centre.z, radius}, {particle.angle, opacity, 0.0f, 0.0f}};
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
            context->DrawInstanced(4, static_cast<UINT>(m_particles.size()), 0, 0);
        }

        /// <summary>
        /// 接地点から路面に沿って砂埃を蹴り出す
        /// </summary>
        /// <param name="position">タイヤ跡の中心（ワールド座標）</param>
        /// <param name="normal">接地面の法線</param>
        /// <param name="motion">接地点の水平移動量</param>
        /// <param name="strength">車速に応じた強さ [0, 1]</param>
        void SandDustRenderer::Emit(const DSMath::Vector3& position, const DSMath::Vector3& normal, const DSMath::Vector3& motion, float strength)
        {
            if (m_materials.empty() || m_particles.size() >= MAX_PARTICLES)
            {
                return;
            }

            // 接地点の移動方向を使うと、後退や横滑りでも砂が進行方向の後ろに残る。
            auto along = motion - normal * motion.Dot(normal);
            along.Normalize();
            const auto side = normal.Cross(along);

            using Random = Utility::RandomGenerator;
            Particle particle {};
            particle.radius   = (0.22f + 0.22f * strength) * Random::GetRandomFloat(0.8f, 1.2f);
            particle.position = position + normal * particle.radius + side * Random::GetRandomFloat(-0.14f, 0.14f);
            particle.velocity = normal * (0.45f + 0.9f * strength) - along * (0.5f + 1.8f * strength) + side * Random::GetRandomFloat(-0.65f, 0.65f);
            particle.lifetime = Random::GetRandomFloat(0.65f, 0.9f) + 0.35f * strength;
            particle.angle    = Random::GetRandomFloat(-DirectX::XM_PI, DirectX::XM_PI);
            m_particles.emplace_back(particle);
        }
    }  // namespace Component
}  // namespace Game
