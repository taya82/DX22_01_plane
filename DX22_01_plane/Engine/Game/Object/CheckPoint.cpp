//インクルード=================================================
#include "CheckPoint.h"

#include <stdexcept>

#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/ShaderType.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            const std::string VS_GATE          = "Assets/Shader/VS/VS_UnlitTexture.hlsl";
            const std::string PS_GATE          = "Assets/Shader/PS/PS_CourseGate.hlsl";
            constexpr float OUTER_RADIUS_RATIO = 1.12f;  // PS_CourseGateの外周に合わせる
            constexpr float RADIAL_MARGIN      = 2.0f;   // 開口部の円弧に対する通過判定の余裕 [m]
            constexpr float BASE_MARGIN        = 1.0f;   // ゲート下辺より低くても通過できる距離 [m]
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
            m_renderer->SetSprite(&m_sprite);
            m_renderer->SetLocalTransform(quad);
            m_renderer->SetRenderSettings({.doubleSided = true});
            m_renderer->SetMaterials({m_sprite.GetMaterial()});
            m_renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_GATE));
            m_renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_GATE, GetShaderEntry()));
            SetHighlighted(false);
        }

        /// <summary>
        /// 通常のゲートとゴールの描画に使用するシェーダーを準備する
        /// </summary>
        bool CheckPoint::LoadAssets()
        {
            using Graphics::Assets::ShaderType;
            return Graphics::Assets::PreloadShader(ShaderType::Vertex, VS_GATE) && Graphics::Assets::PreloadShader(ShaderType::Pixel, PS_GATE)
                   && Graphics::Assets::PreloadShader(ShaderType::Pixel, PS_GATE, "GoalMain");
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
        /// 通過済みのチェックポイントを赤色にする
        /// </summary>
        void CheckPoint::MarkPassed()
        {
            m_renderer->SetColor(1.0f, 0.0f, 0.0f, 1.0f);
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
