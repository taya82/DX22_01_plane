//インクルード=================================================
#include "SpriteRenderer.h"
#include "Engine/System/Debug/Profiler.h"
#include <d3d11.h>

#include <algorithm>

#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/Sprite.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Render/Device.h"
#include "Transform.h"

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
        SpriteRenderer::SpriteRenderer(Game::Object::GameObject& owner) :
            Renderer(owner),
            m_frame(0)
        {}

        /// <summary>
        /// 初期化
        /// </summary>
        void SpriteRenderer::OnAwake()
        {
            Renderer::OnAwake();

            SetLocalTransform(DSMath::Matrix::Identity);
        }

        /// <summary>
        /// スプライトの描画
        /// </summary>
        void SpriteRenderer::Draw(const System::Scene::RenderCamera&)
        {
            if (!m_pSprite || !m_pTransform)
            {
                return;
            }

            // 描画状態のオーバーライドをスコープ内で適用する
            const System::Render::RenderStateScope renderStateScope(m_renderSettings);

            // 描画前の処理
            BeforeDraw();

            PROFILE_COUNT(draws++);
            System::Render::GetDeviceContext()->Draw(m_pSprite->GetBufferDesc().vertexCount,  // 頂点数
                                                     0);
        }

        /// <summary>
        /// スプライトの描画色と不透明度を設定する
        /// </summary>
        void SpriteRenderer::SetColor(float r, float g, float b, float a)
        {
            if (m_pSprite && m_pSprite->GetMaterial())
            {
                m_pSprite->GetMaterial()->SetDiffuse({r, g, b, a});
            }
        }

        /// <summary>
        /// ローカル変換行列を設定する
        /// </summary>
        /// <param name="transform">変換行列</param>
        void SpriteRenderer::SetLocalTransform(const DSMath::Matrix& transform)
        {
            m_localTransform = transform;

            const DirectX::BoundingBox quad(DSMath::Vector3::Zero, DSMath::Vector3(0.5f, 0.5f, 0.0f));
            DirectX::BoundingBox bounds;
            quad.Transform(bounds, transform);

            m_localBounds = Game::Math::Bounds(bounds.Center, bounds.Extents);
        }

        /// <summary>
        /// 描画前の処理をする内部関数
        /// </summary>
        void SpriteRenderer::BeforeDraw()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // UVの更新
            if (m_frame >= 0)
            {
                UpdateUVCoord();
            }

            // --- ワールドの行列と逆転置行列を定数バッファに書き込む ---
            const DSMath::Matrix world = m_localTransform * m_pTransform->GetWorldMatrix();
            DSMath::Matrix data[2]     = {world.Transpose(), world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            // UV行列を定数バッファに書き込む
            BufferWriter::WriteBuffer("TextureBuffer", m_uvMatrix);

            m_pSprite->BindBuffer();

            // --- シェーダーのセット ---
            for (const auto& shader : m_shaders)
            {
                if (shader)
                {
                    API::Shader().Bind(shader);
                }
            }

            // --- マテリアルのセット ---
            for (const auto& mtrl : m_materials)
            {
                if (mtrl)
                {
                    mtrl->Bind();
                }
            }
        }

        /// <summary>
        /// スプライトシート内の任意の矩形をUV変換に設定する
        /// </summary>
        void SpriteRenderer::SetUVRect(float u, float v, float width, float height)
        {
            m_frame = -1;
            m_uvMatrix = (DSMath::Matrix::CreateScale(width, height, 1.0f) * DSMath::Matrix::CreateTranslation(u, v, 0.0f)).Transpose();
        }

        /// <summary>
        /// UV座標を更新する内部関数
        /// </summary>
        void SpriteRenderer::UpdateUVCoord()
        {
            int splitX = m_pSprite->GetSplitX();
            int splitY = m_pSprite->GetSplitY();

            if (splitX <= 0 || splitY <= 0)
            {
                return;
            }

            const int total = splitX * splitY;
            m_frame         = std::clamp(m_frame, 0, total - 1);

            const float uw = 1.0f / splitX;
            const float vh = 1.0f / splitY;

            const int uIndex = m_frame % splitX;
            const int vIndex = m_frame / splitX;

            //UVの行列作成
            m_uvMatrix = DSMath::Matrix::CreateScale(uw, vh, 1.0f);
            m_uvMatrix *= DSMath::Matrix::CreateTranslation(static_cast<float>(uIndex), static_cast<float>(vIndex), 0.0f).Transpose();
        }
    }  // namespace Component
}  // namespace Game
