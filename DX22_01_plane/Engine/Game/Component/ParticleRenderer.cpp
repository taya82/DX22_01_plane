//インクルード=================================================
#include "ParticleRenderer.h"

#include <array>
#include <cstdint>
#include <utility>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/Graphics/Assets/Texture.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Render/Device.h"
#include "Engine/System/Render/Pipeline.h"
#include "ParticleSystem.h"

// API
#include "Engine/API/ShaderManagerAPI.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr std::size_t BATCH_SIZE = 256;  // ParticleCommon.hlsl の定数バッファと揃える。

            /// <summary>
            /// 描画設定をパイプラインの合成方法に変換する。
            /// </summary>
            /// <param name="blend">エフェクトに指定された色の合成方法</param>
            /// <returns>描画パイプラインに設定するブレンドステート</returns>
            System::Render::BlendState GetBlendState(Data::ParticleBlend blend)
            {
                using System::Render::BlendState;

                switch (blend)
                {
                    case Data::ParticleBlend::Additive:
                        return BlendState::BS_ADDITIVE;
                    case Data::ParticleBlend::Subtractive:
                        return BlendState::BS_SUBTRACTION;
                    default:
                        return BlendState::BS_ALPHABLEND;
                }
            }
        }  // namespace

        /// <summary>
        /// 描画する粒子の参照元を設定する。
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="system">描画する粒子を保持するシステム</param>
        ParticleRenderer::ParticleRenderer(Game::Object::GameObject& owner, my::observer_ptr<const ParticleSystem> system) :
            Renderer(owner),
            m_pSystem(system)
        {}

        /// <summary>
        /// 粒子はワールド座標に残るため、所有者の原点でカリングしない。
        /// </summary>
        void ParticleRenderer::OnAwake()
        {
            Renderer::OnAwake();

            // 半透明の粒子が重なっても奥の粒子が見えるよう、深度は読み取りだけにする。
            m_renderSettings.depthReadOnly = true;
            SetFrustumCullingEnabled(false);
        }

        /// <summary>
        /// 同じ描画設定のエフェクトが共有するリソースを探す。
        /// </summary>
        /// <param name="settings">検索する描画設定</param>
        /// <returns>設定が一致する描画リソース。未準備の場合はnullptr</returns>
        my::observer_ptr<const ParticleRenderer::Resources> ParticleRenderer::FindResources(const Data::ParticleRenderSettings& settings) const
        {
            for (const auto& resources : m_resources)
            {
                if (resources.settings == settings)
                {
                    return &resources;
                }
            }

            return nullptr;
        }

        /// <summary>
        /// 読み込み済みのシェーダーとテクスチャを取得し、描画時に使うマテリアルを用意する。
        /// </summary>
        /// <param name="settings">使用するシェーダー、テクスチャ、合成方法の設定</param>
        /// <returns>準備済み、または新たに準備できた場合はtrue。アセットの取得やマテリアルの作成に失敗した場合はfalse</returns>
        bool ParticleRenderer::Prepare(const Data::ParticleRenderSettings& settings)
        {
            // エフェクトが異なっても、描画設定が同じならリソースを共有する。
            if (FindResources(settings))
            {
                return true;
            }

            using Graphics::Assets::Material;
            using Graphics::Assets::ShaderType;

            // テクスチャの指定がない場合は、粒子ごとの色だけで描画する。
            auto vertexShader = Graphics::Assets::GetLoadedShader(ShaderType::Vertex, settings.vertexShader);
            auto pixelShader  = Graphics::Assets::GetLoadedShader(ShaderType::Pixel, settings.pixelShader);
            auto texture      = settings.texture.empty() ? nullptr : Graphics::Assets::GetLoadedTexture(settings.texture);

            if (!vertexShader || !pixelShader || (!settings.texture.empty() && !texture))
            {
                System::Debug::Logger::Warn("Particle assets are not loaded: ",
                                            settings.vertexShader,
                                            ", ",
                                            settings.pixelShader,
                                            ", ",
                                            settings.texture);
                return false;
            }

            // 粒子の色をそのまま反映するため、マテリアルの拡散色は白にする。
            Material::Data data {};
            data.diffuse       = Common::Math::Color(1.0f, 1.0f, 1.0f, 1.0f);
            data.textureEnable = texture != nullptr;

            auto material = std::make_shared<Material>();
            if (!material->Create(data, {texture, settings.texture}))
            {
                return false;
            }

            m_resources.push_back({settings, std::move(vertexShader), std::move(pixelShader), std::move(material)});
            return true;
        }

        /// <summary>
        /// 表示できる粒子がある場合だけ描画対象にする。
        /// </summary>
        /// <returns>描画が有効で、粒子と描画リソースが存在する場合はtrue</returns>
        bool ParticleRenderer::IsRenderEnabled() const
        {
            return m_pSystem && !m_pSystem->GetParticles().empty() && !m_resources.empty() && Renderer::IsRenderEnabled();
        }

        /// <summary>
        /// 半透明の重なり順を保つため、同じ設定が連続する区間だけをまとめる。
        /// </summary>
        /// <param name="camera">描画に使用するカメラ。ビュー行列と射影行列は頂点シェーダーで参照する。</param>
        void ParticleRenderer::Draw(const System::Scene::RenderCamera&)
        {
            auto particles = m_pSystem->GetParticles();

            while (!particles.empty())
            {
                const auto& effect = particles.front().effect;
                std::size_t count  = 1;

                // 先頭から描画設定が一致する粒子を、定数バッファに収まる分だけまとめる。
                while (count < particles.size() && count < BATCH_SIZE)
                {
                    const auto& next = particles[count].effect;
                    if (next != effect && next->render != effect->render)
                    {
                        break;
                    }

                    ++count;
                }

                if (const auto resources = FindResources(effect->render))
                {
                    DrawBatch(*resources, particles.first(count));
                }

                // 描画できなかった場合も、この区間の分だけ先へ進む。
                particles = particles.subspan(count);
            }
        }

        /// <summary>
        /// 描画設定を適用し、粒子ごとの位置・半径・回転・色を定数バッファに渡す。
        /// </summary>
        /// <param name="resources">この描画で共有するシェーダー、マテリアルと合成方法</param>
        /// <param name="particles">同じ描画設定で一度に描画する粒子の範囲</param>
        void ParticleRenderer::DrawBatch(const Resources& resources, std::span<const Data::Particle> particles) const
        {
            // ParticleCommon.hlsl の ParticleInstance と同じ順序で、各項目を16バイトずつ配置する。
            struct Instance
            {
                Common::Math::Vector4 centreRadius;
                Common::Math::Vector4 rotation;
                Common::Math::Color color;
            };
            static_assert(sizeof(Instance) == sizeof(float) * 12);

            std::array<Instance, BATCH_SIZE> instances {};
            for (std::size_t i = 0; i < particles.size(); ++i)
            {
                const auto& particle = particles[i];
                const auto& centre   = particle.position;
                instances[i]         = {{centre.x, centre.y, centre.z, particle.radius}, {particle.rotation, 0.0f, 0.0f, 0.0f}, particle.color};
            }

            // この区間だけ合成方法を切り替え、描画後に元の状態へ戻す。
            auto settings  = m_renderSettings;
            settings.blend = GetBlendState(resources.settings.blend);
            const System::Render::RenderStateScope renderStateScope(settings);

            Graphics::Resources::BufferWriter::WriteBuffer("ParticleBuffer", instances);
            API::Shader().Bind(resources.vertexShader);
            API::Shader().Bind(resources.pixelShader);
            resources.material->Bind();

            // 1粒子につき4頂点でカメラを向く板を描く。
            const auto context = System::Render::GetDeviceContext();
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

#if defined(ENABLE_PROFILER)
            if (m_particleCounter != System::Debug::Profiler::CounterID::Invalid)
            {
                System::Debug::Profiler::Counter(m_particleCounter) += static_cast<std::int64_t>(particles.size());
            }
#endif

            PROFILE_COUNT(draws++);
            context->DrawInstanced(4, static_cast<UINT>(particles.size()), 0, 0);
        }
    }  // namespace Component
}  // namespace Game
