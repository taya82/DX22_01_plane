//インクルード=================================================
#include "SandDustRenderer.h"
#include "Engine/System/Debug/Profiler.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/Texture.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Render/Device.h"
#include "Engine/Utility/RandomGenerator.h"
#include "Engine/Utility/Timer.h"
#include "Rigidbody.h"
#include "Suspension.h"

// API
#include "Engine/API/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float LAUNCH_MAX_SPEED      = 20.0f;  // 急加速を検出する上限車速 [m/s]
            constexpr float LAUNCH_ACCELERATION   = 3.0f;   // 噴き上げを開始する加速度 [m/s²]
            constexpr float LAUNCH_REARM_ACCEL    = 0.8f;   // 次の急加速を受け付ける加速度 [m/s²]
            constexpr float LAUNCH_RESPONSE_TIME  = 0.08f;  // 加速度を平滑化する時間 [s]
            constexpr int LAUNCH_BURST_PER_WHEEL  = 24;     // 最初に一気に弾く粒子数 [個/輪]
            constexpr int LAUNCH_TRAIL_PER_WHEEL  = 32;     // 続けて巻き上げる粒子数 [個/輪]
            constexpr float LAUNCH_TRAIL_DURATION = 1.5f;   // 追加の砂煙を出す時間 [s]
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">砂埃を発生させる車両</param>
        /// <param name="groundBody">砂地の接地判定に使う剛体</param>
        SandDustRenderer::SandDustRenderer(Game::Object::GameObject& owner, my::observer_ptr<Rigidbody> groundBody) :
            Renderer(owner),
            m_pGroundBody(groundBody),
            m_wheels {}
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

            // 粒子は接地点に残るため、車両の原点でカリングしない。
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
        /// 砂埃を発生させる車両を設定する。
        /// </summary>
        /// <param name="car">設定する車両</param>
        void SandDustRenderer::SetOwnerCar(my::observer_ptr<Game::Object::Car> car)
        {
            if (m_pCar != car)
            {
                ResetWheelHistory();
            }
            m_pCar = car;
        }

        /// <summary>
        /// 車体の再配置前の接地、滞空、発進を次の固定更新へ持ち越さない。
        /// </summary>
        void SandDustRenderer::ResetWheelHistory()
        {
            m_wheels = {};
            m_airborneTime.reset();
            m_launchBurst  = false;
            m_landingBurst = false;
            ResetLaunchDust();
        }

        /// <summary>
        /// 再開時に古い位置から粒子が飛ばないよう、接地履歴と粒子を消去する。
        /// </summary>
        void SandDustRenderer::OnDisable()
        {
            ResetWheelHistory();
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

            m_launchBurst  = false;
            m_landingBurst = false;
            EmitFromWheels();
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

        /// <summary>
        /// 着地した車輪から砂を弾き、接地中は車速と急加速に応じて砂埃を発生させる。
        /// </summary>
        void SandDustRenderer::EmitFromWheels()
        {
            if (!m_pCar || !m_pGroundBody || m_pGroundBody->IsPendingDestroy())
            {
                m_wheels = {};
                m_airborneTime.reset();
                ResetLaunchDust();
                return;
            }

            const auto& suspensions = m_pCar->GetSuspensions();
            if (m_pCar->CountGroundedWheels() == 0)
            {
                if (m_airborneTime.has_value()
                    || std::any_of(suspensions.begin(),
                                   suspensions.end(),
                                   [](const auto& suspension)
                                   {
                                       return suspension && suspension->GetState().wasGrounded;
                                   }))
                {
                    m_airborneTime = m_airborneTime.value_or(0.0f) + Utility::Timer::FIXED_DELTA_TIME;
                }
                m_wheels = {};
                ResetLaunchDust();
                return;
            }

            constexpr float MIN_LANDING_AIR_TIME = 0.15f;
            const float airborneTime             = m_airborneTime.value_or(0.0f);
            m_airborneTime.reset();  // 最初の接地ステップで消費し、後から着く車輪では再発生させない。
            const auto ground    = m_pGroundBody->GetActorHandle();
            const float speed    = m_pCar->CalculatePlanarSpeedMps();
            const float strength = std::clamp((speed - DUST_START_SPEED) / (DUST_FULL_SPEED - DUST_START_SPEED), 0.0f, 1.0f);

            using DriveState      = Game::State::CarDriveState::State;
            const auto driveState = m_pCar->GetDriveState();
            const int launchCount =
                UpdateLaunchDustCount(speed, driveState == DriveState::Forward || driveState == DriveState::Reverse, m_pCar->IsWheelSpinning());
            DSMath::Vector3 driveDirection = DSMath::Vector3::Zero;
            if (launchCount > 0)
            {
                if (const auto transform = m_pCar->FindComponent<Transform>())
                {
                    const float sign = driveState == DriveState::Reverse ? -1.0f : 1.0f;
                    driveDirection   = transform->GetForward() * sign;
                }
            }

            // 低速では砂を少しずつ蹴り、高速になるほど単位時間あたりの発生数を大きく増やす。
            const float rate   = DUST_MAX_RATE * strength * (0.5f + 0.5f * strength);
            const float amount = rate * Utility::Timer::FIXED_DELTA_TIME;

            for (std::size_t i = 0; i < suspensions.size(); ++i)
            {
                auto& wheel            = m_wheels[i];
                const auto& suspension = suspensions[i];
                const auto centre      = suspension ? suspension->FindTreadContactCentre(ground) : std::nullopt;
                if (!centre)
                {
                    wheel.previous.reset();
                    continue;
                }

                const auto& contact = suspension->GetState();
                if (!wheel.previous || !contact.wasGrounded)
                {
                    if (airborneTime >= MIN_LANDING_AIR_TIME)
                    {
                        m_landingBurst = true;
                        EmitLandingDust(contact.hitPosition, contact.hitNormal, airborneTime);
                    }
                    // 通常の走行砂煙は次の更新から車輪ごとにタイミングをずらす。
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
                if (launchCount > 0)
                {
                    EmitLaunchDust(*centre, contact.hitNormal, driveDirection, launchCount);
                }
                wheel.previous = centre;
            }
        }

        /// <summary>
        /// 接地点から駆動方向の後ろへ砂を蹴り、横に広がる濃い砂煙を残す。
        /// </summary>
        void SandDustRenderer::EmitLaunchDust(const DSMath::Vector3& position,
                                              const DSMath::Vector3& normal,
                                              const DSMath::Vector3& driveDirection,
                                              int count)
        {
            if (m_materials.empty() || m_particles.size() >= MAX_PARTICLES)
            {
                return;
            }

            auto along = driveDirection - normal * driveDirection.Dot(normal);
            if (along.LengthSquared() < 1.0e-6f)
            {
                const auto axis = std::abs(normal.x) < 0.8f ? DSMath::Vector3::UnitX : DSMath::Vector3::UnitZ;
                along           = normal.Cross(axis);
            }
            along.Normalize();
            const auto side = normal.Cross(along);

            using Random = Utility::RandomGenerator;
            for (int i = 0; i < count && m_particles.size() < MAX_PARTICLES; ++i)
            {
                Particle particle {};
                particle.position           = position + side * Random::GetRandomFloat(-0.35f, 0.35f);
                particle.velocity           = -along * Random::GetRandomFloat(6.0f, 14.0f) + side * Random::GetRandomFloat(-6.0f, 6.0f)
                                              + normal * Random::GetRandomFloat(2.5f, 7.0f);
                particle.radius             = Random::GetRandomFloat(0.85f, 1.65f);
                particle.lifetime           = Random::GetRandomFloat(1.25f, 1.85f);
                particle.angle              = Random::GetRandomFloat(-DirectX::XM_PI, DirectX::XM_PI);
                particle.expandsFromContact = true;
                m_particles.emplace_back(particle);
            }
        }

        /// <summary>
        /// 接地点を中心に、砂を路面に沿って放射状に弾く。
        /// </summary>
        void SandDustRenderer::EmitLandingDust(const DSMath::Vector3& position, const DSMath::Vector3& normal, float airborneTime)
        {
            if (m_materials.empty())
            {
                return;
            }

            const auto axis = std::abs(normal.x) < 0.8f ? DSMath::Vector3::UnitX : DSMath::Vector3::UnitZ;
            auto tangent    = normal.Cross(axis);
            tangent.Normalize();
            const auto bitangent = normal.Cross(tangent);

            using Random                      = Utility::RandomGenerator;
            constexpr int PARTICLES_PER_WHEEL = 10;
            const float jumpScale             = 1.0f + 0.65f * (std::min)(airborneTime, 1.0f);
            const float rotation              = Random::GetRandomFloat(0.0f, DirectX::XM_2PI);
            for (int i = 0; i < PARTICLES_PER_WHEEL && m_particles.size() < MAX_PARTICLES; ++i)
            {
                const float angle  = rotation + i * (DirectX::XM_2PI / PARTICLES_PER_WHEEL);
                const auto outward = tangent * std::cos(angle) + bitangent * std::sin(angle);
                Particle particle {};
                particle.radius   = Random::GetRandomFloat(0.48f, 0.78f) * jumpScale;
                particle.position = position;
                // 路面に沿って大きく弾き、立ち上がる砂の高さにばらつきをつける。
                particle.velocity = (outward * Random::GetRandomFloat(7.5f, 11.0f) + normal * Random::GetRandomFloat(1.8f, 3.8f)) * jumpScale;
                particle.lifetime = Random::GetRandomFloat(0.70f, 0.95f);
                particle.angle    = Random::GetRandomFloat(-DirectX::XM_PI, DirectX::XM_PI);
                particle.expandsFromContact = true;
                m_particles.emplace_back(particle);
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

        /// <summary>
        /// 砂埃の状態をリセット
        /// </summary>
        void SandDustRenderer::ResetLaunchDust()
        {
            m_previousSpeed.reset();
            m_launchAcceleration = 0.0f;
            m_launchTimeLeft     = 0.0f;
            m_launchArmed        = true;
        }

        /// <summary>
        /// 駆動中の車速の伸びから急加速を検出し、この固定ステップで各輪から出す個数を返す内部関数
        /// </summary>
        /// <param name="speed">現在の車速 [m/s]</param>
        /// <param name="isDriving">駆動中かどうか</param>
        /// <param name="isWheelSpinning">車輪が空転しているかどうか</param>
        /// <returns>この固定ステップで出す個数</returns>
        int SandDustRenderer::UpdateLaunchDustCount(float speed, bool isDriving, bool isWheelSpinning)
        {
            constexpr float DT        = Utility::Timer::FIXED_DELTA_TIME;
            const float previousSpeed = m_previousSpeed.value_or(speed);
            m_previousSpeed           = speed;

            if (!isDriving)
            {
                m_launchAcceleration = 0.0f;
                m_launchTimeLeft     = 0.0f;
                m_launchArmed        = true;
                return 0;
            }

            const float acceleration = (speed - previousSpeed) / DT;
            m_launchAcceleration     = std::lerp(m_launchAcceleration, acceleration, DT / (LAUNCH_RESPONSE_TIME + DT));

            int count = 0;
            if (m_launchTimeLeft <= 0.0f)
            {
                if (m_launchAcceleration <= LAUNCH_REARM_ACCEL && !isWheelSpinning)
                {
                    m_launchArmed = true;
                }
                if (!m_launchArmed || previousSpeed > LAUNCH_MAX_SPEED || (!isWheelSpinning && m_launchAcceleration < LAUNCH_ACCELERATION))
                {
                    return 0;
                }

                m_launchArmed    = false;
                m_launchBurst    = true;
                m_launchTimeLeft = LAUNCH_TRAIL_DURATION;
                count            = LAUNCH_BURST_PER_WHEEL;
            }

            // 残り個数の差を取ると、固定刻みの端数も含めて予定数を出し切れる。
            const auto remainingCount = [](float timeLeft)
            {
                return static_cast<int>(std::ceil((timeLeft / LAUNCH_TRAIL_DURATION) * LAUNCH_TRAIL_PER_WHEEL));
            };
            const float nextTimeLeft = (std::max)(0.0f, m_launchTimeLeft - DT);
            count += remainingCount(m_launchTimeLeft) - remainingCount(nextTimeLeft);
            m_launchTimeLeft = nextTimeLeft;
            return count;
        }
    }  // namespace Component
}  // namespace Game
