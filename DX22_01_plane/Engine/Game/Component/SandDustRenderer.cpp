//インクルード=================================================
#include "SandDustRenderer.h"

#include <algorithm>
#include <array>

#include "Rigidbody.h"
#include "Suspension.h"
#include "engine/BufferWriter.h"
#include "engine/Material.h"
#include "engine/ShaderType.h"
#include "engine/game/object/Car.h"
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
        /// <param name="owner">砂埃を発生させる車両</param>
        /// <param name="groundBody">砂地の接地判定に使う剛体</param>
        SandDustRenderer::SandDustRenderer(Game::Object::GameObject& owner, my::observer_ptr<Rigidbody> groundBody) :
            Renderer(owner),
            m_pGroundBody(groundBody),
            m_wheels {}
        {}

        /// <summary>
        /// 砂埃の描画状態とマテリアルを設定する
        /// </summary>
        void SandDustRenderer::OnAwake()
        {
            Renderer::OnAwake();

            m_renderSettings.depthReadOnly = true;

            // 粒子は接地点に残るため、車両の原点でカリングしない。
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
        /// 再開時に古い位置から粒子が飛ばないよう、接地履歴と粒子を消去する。
        /// </summary>
        void SandDustRenderer::OnDisable()
        {
            m_wheels = {};
            m_particles.clear();
        }

        /// <summary>
        /// 砂埃を移動し、寿命を迎えた粒子を取り除いてから今回の接地点に粒子を追加する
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

            EmitFromWheels();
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
        /// 砂地に連続して接地している車輪から、車速に応じた間隔で粒子を発生させる内部関数
        /// </summary>
        void SandDustRenderer::EmitFromWheels()
        {
            if (!m_pCar || !m_pGroundBody || m_pGroundBody->IsPendingDestroy())
            {
                m_wheels = {};
                return;
            }

            const auto ground    = m_pGroundBody->GetActorHandle();
            const float speed    = m_pCar->CalculatePlanarSpeedMps();
            const float strength = std::clamp((speed - DUST_START_SPEED) / (DUST_FULL_SPEED - DUST_START_SPEED), 0.0f, 1.0f);

            // 低速では砂を少しずつ蹴り、高速になるほど単位時間あたりの発生数を大きく増やす。
            const float rate = DUST_MAX_RATE * strength * (0.5f + 0.5f * strength);
            const float amount = rate * Utility::Timer::FIXED_DELTA_TIME;

            const auto& suspensions = m_pCar->GetSuspensions();
            for (std::size_t i = 0; i < suspensions.size(); ++i)
            {
                auto& wheel            = m_wheels[i];
                const auto& suspension = suspensions[i];
                const auto centre      = suspension->FindTreadContactCentre(ground);
                if (!centre)
                {
                    wheel.previous.reset();
                    continue;
                }

                // 着地・リスポーン直後は始点だけを記録し、車輪ごとに発生のタイミングをずらす。
                const auto& contact = suspension->GetState();
                if (!wheel.previous || !contact.wasGrounded)
                {
                    wheel.remainder = static_cast<float>(i) / Game::Object::Car::WHEEL_COUNT;
                }
                else
                {
                    wheel.remainder += amount;
                    if (wheel.remainder >= 1.0f)
                    {
                        wheel.remainder -= 1.0f;
                        const auto motion = *centre - *wheel.previous;
                        Emit(*centre, contact.hitNormal, DSMath::Vector3(motion.x, 0.0f, motion.z), strength);
                    }
                }
                wheel.previous = centre;
            }
        }

        /// <summary>
        /// 接地点から路面に沿って砂埃を蹴り出す内部関数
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
            // 発生時の車速で粒径と寿命を決める。高速で巻き上げた砂は大きく広がり、車の後方に長く残る。
            particle.radius   = (0.14f + 0.98f * strength) * Random::GetRandomFloat(0.8f, 1.2f);
            particle.position = position + normal * particle.radius + side * Random::GetRandomFloat(-0.14f, 0.14f);
            particle.velocity = normal * (0.45f + 0.9f * strength) - along * (0.5f + 1.8f * strength) + side * Random::GetRandomFloat(-0.65f, 0.65f);
            particle.lifetime = Random::GetRandomFloat(0.40f, 0.55f) + 0.74f * strength;
            particle.angle    = Random::GetRandomFloat(-DirectX::XM_PI, DirectX::XM_PI);
            m_particles.emplace_back(particle);
        }
    }  // namespace Component
}  // namespace Game
