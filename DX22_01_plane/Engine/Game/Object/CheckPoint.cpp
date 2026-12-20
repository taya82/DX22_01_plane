//インクルード=================================================
#include "CheckPoint.h"

#include <algorithm>
#include <stdexcept>

#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/ShaderType.h"

// API
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            const std::string VS_GATE          = "Assets/Shader/VS/VS_UnlitTexture.hlsl";
            const std::string PS_GATE          = "Assets/Shader/PS/PS_CourseGate.hlsl";
            constexpr DSMath::Vector3 PASS_BLUE {0.12f, 0.94f, 1.0f};  // 通過済みのゲートと前方のアーチの共通色
            constexpr float OUTER_RADIUS_RATIO = 1.12f;  // PS_CourseGateの外周に合わせる
            constexpr float RADIAL_MARGIN      = 3.0f;   // 開口部の円弧に対する通過判定の余裕 [m]
            constexpr float BASE_MARGIN        = 1.5f;   // ゲート下辺より低くても通過できる距離 [m]
            constexpr float PASS_DURATION      = 0.30f;  // 光が両端から頂点に集まり、消えるまでの時間 [s]
            constexpr float FIRST_ARCH_LEAD    = 1.5f;   // 最初のアーチが車の前に現れる距離 [m]
            constexpr float ARCH_SPACING       = 1.0f;   // アーチ同士の前後間隔 [m]
            constexpr float ARCH_TRAVEL        = 0.3f;   // 各アーチが消えるまでに車から遠ざかる距離 [m]
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        /// <param name="placement">チェックポイントの情報</param>
        CheckPoint::CheckPoint(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, const Placement& placement) :
            GameObject(layer, scene),
            m_placement(placement)
        {}

        /// <summary>
        /// 配置の原点を地面に置き、半円の外接矩形だけを描画する
        /// </summary>
        void CheckPoint::OnAwake()
        {
            using Graphics::Assets::ShaderType;
            GameObject::OnAwake();
            m_pTransform->SetPosition(m_placement.base);
            m_pTransform->SetRotation(0.0f, m_placement.yaw, 0.0f);

            m_sprite.Create();
            m_renderer = AddComponent<Component::SpriteRenderer>();
            if (!m_renderer || !m_sprite.GetMaterial())
            {
                throw std::runtime_error("Failed to initialize course gate");
            }
            const float outer = m_placement.radius * OUTER_RADIUS_RATIO;
            const auto quad   = DSMath::Matrix::CreateScale(outer * 2.0f, outer, 1.0f) * DSMath::Matrix::CreateTranslation(0.0f, outer * 0.5f, 0.0f);
            const auto vertexShader = Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_GATE);
            m_renderer->SetSprite(&m_sprite);
            m_renderer->SetMaterials({m_sprite.GetMaterial()});
            m_renderer->SetShader(vertexShader);
            m_renderer->SetLocalTransform(quad);
            m_renderer->SetRenderSettings({.doubleSided = true});
            m_renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_GATE, GetShaderEntry()));
            const auto waveShader = Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_GATE, "WaveMain");
            for (auto& arch : m_waveArches)
            {
                arch.renderer = AddComponent<Component::SpriteRenderer>();
                arch.material = std::make_shared<Graphics::Assets::Material>();
                if (!arch.renderer || !arch.material->Create({}))
                {
                    throw std::runtime_error("Failed to initialize checkpoint wave");
                }
                arch.renderer->SetSprite(&m_sprite);
                arch.renderer->SetMaterials({arch.material});
                arch.renderer->SetShader(vertexShader);
                arch.renderer->SetShader(waveShader);
                arch.renderer->SetRenderSettings({.depthReadOnly = true, .doubleSided = true});
                arch.renderer->Deactivation();
            }
            SetHighlighted(false);
        }

        /// <summary>
        /// 通過したゲートの光と、車の前方へ送り出した波を進める
        /// </summary>
        void CheckPoint::Update()
        {
            GameObject::Update();
            if (m_passElapsed < WAVE_DURATION)
            {
                m_passElapsed = (std::min)(WAVE_DURATION, m_passElapsed + API::Timer().GetDeltaTime());
                m_renderer->SetColor(PASS_BLUE.x, PASS_BLUE.y, PASS_BLUE.z, GetPassEffectProgress());
                UpdatePassWave();
            }
        }

        /// <summary>
        /// ゲートの頂点の光と走行HUDで共用する通過演出の進行度を返す
        /// </summary>
        float CheckPoint::GetPassEffectProgress() const
        {
            return (std::min)(1.0f, m_passElapsed / PASS_DURATION);
        }

        /// <summary>
        /// 手前から順に短い間隔でアーチを出し、それぞれが少し膨らんで消える
        /// </summary>
        void CheckPoint::UpdatePassWave()
        {
            for (std::size_t index = 0; index < m_waveArches.size(); ++index)
            {
                auto& arch        = m_waveArches[index];
                const float order = static_cast<float>(index);
                const float start = order * WAVE_INTERVAL;
                if (m_passElapsed < start || m_passElapsed >= start + WAVE_LIFETIME)
                {
                    arch.renderer->Deactivation();
                    continue;
                }

                const float progress = (m_passElapsed - start) / WAVE_LIFETIME;
                const float outer    = m_placement.radius * OUTER_RADIUS_RATIO * (0.85f + 0.15f * progress);
                const float lead     = FIRST_ARCH_LEAD + order * ARCH_SPACING + progress * ARCH_TRAVEL;
                auto offset          = m_passVelocity * m_passElapsed + m_waveDirection * lead;
                offset.y += outer * 0.5f;
                arch.renderer->SetLocalTransform(DSMath::Matrix::CreateScale(outer * 2.0f, outer, 1.0f) * DSMath::Matrix::CreateTranslation(offset));
                arch.material->SetEmission({PASS_BLUE.x, PASS_BLUE.y, PASS_BLUE.z, progress});
                arch.renderer->Activation();
            }
        }

        /// <summary>
        /// 通常のゲートとゴールの描画に使用するシェーダーを準備する
        /// </summary>
        bool CheckPoint::LoadAssets()
        {
            using Graphics::Assets::ShaderType;
            return Graphics::Assets::PreloadShader(ShaderType::Vertex, VS_GATE) && Graphics::Assets::PreloadShader(ShaderType::Pixel, PS_GATE)
                   && Graphics::Assets::PreloadShader(ShaderType::Pixel, PS_GATE, "GoalMain")
                   && Graphics::Assets::PreloadShader(ShaderType::Pixel, PS_GATE, "WaveMain");
        }

        /// <summary>
        /// 手前から奥へ横切った交点が余裕を含む判定範囲内なら、その物理ステップ内での通過割合を返す
        /// </summary>
        /// <param name="from">始点</param>
        /// <param name="to">終点</param>
        /// <returns>通過割合、またはnullopt</returns>
        std::optional<float> CheckPoint::FindCrossing(const DSMath::Vector3& from, const DSMath::Vector3& to) const
        {
            const auto center = m_pTransform->GetPosition();
            const auto normal = m_pTransform->GetForward();
            const float start = (from - center).Dot(normal);
            const float end   = (to - center).Dot(normal);
            if (start >= 0.0f || end < 0.0f)
            {
                return std::nullopt;
            }

            const float fraction = -start / (end - start);
            const auto hit       = DSMath::Vector3::Lerp(from, to, fraction) - center;
            const float x        = hit.Dot(m_pTransform->GetRight());
            const float radius   = m_placement.radius + RADIAL_MARGIN;
            if (hit.y < -BASE_MARGIN || x * x + hit.y * hit.y > radius * radius)
            {
                return std::nullopt;
            }
            return fraction;
        }

        /// <summary>
        /// 次に通過するゲートを明るく表示する
        /// </summary>
        /// <param name="highlighted">明るくするかどうか</param>
        void CheckPoint::SetHighlighted(bool highlighted)
        {
            const auto color = highlighted ? GetHighlightColor() : DSMath::Color(0.35f, 0.41f, 0.45f, 1.0f);
            m_renderer->SetColor(color.x, color.y, color.z, color.w);
        }

        /// <summary>
        /// 通過したゲートを青くして、両端の白い光と前方の青いアーチを同時に出す
        /// </summary>
        /// <param name="carVelocity">通過時の車の速度（ワールド座標）[m/s]</param>
        void CheckPoint::MarkPassed(const DSMath::Vector3& carVelocity)
        {
            m_passVelocity  = DSMath::Vector3(carVelocity.Dot(m_pTransform->GetRight()), carVelocity.y, carVelocity.Dot(m_pTransform->GetForward()));
            m_waveDirection = DSMath::Vector3::UnitZ;
            if (m_passVelocity.LengthSquared() > 0.01f)
            {
                m_passVelocity.Normalize(m_waveDirection);
            }
            m_passElapsed = 0.0f;
            m_renderer->SetColor(PASS_BLUE.x, PASS_BLUE.y, PASS_BLUE.z, GetPassEffectProgress());
            UpdatePassWave();
        }

        /// <summary>
        /// ゲートの表示を切り替える。非表示の間はゲートの描画も更新も止まる
        /// </summary>
        /// <param name="visible">表示するかどうか</param>
        void CheckPoint::SetVisible(bool visible)
        {
            if (visible)
            {
                Activation();
            }
            else
            {
                Deactivation();
            }
        }
    }  // namespace Object
}  // namespace Game
