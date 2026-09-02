//インクルード=================================================
#include "SpriteRenderer.h"

#include <algorithm>

#include "Transform.h"
#include "engine/BufferWriter.h"
#include "engine/Material.h"
#include "engine/Sprite.h"
#include "engine/system/render/RenderSystem.h"

// API
#include "engine/api/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;
namespace Render = System::Render;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        SpriteRenderer::SpriteRenderer() :
            m_frame(0)
        {}

        /// <summary>
        /// 初期化
        /// </summary>
        void SpriteRenderer::Initialize()
        {
            Renderer::Initialize();

            // ローカル空間のBoundsを計算してキャッシュ
            DSMath::Vector3 center(0.0f, 0.0f, 0.0f);
            DSMath::Vector3 extents(0.5f, 0.5f, 0.0f);  // 1.0f x 1.0f のQuadの半分

            m_localBounds = Game::Math::Bounds(center, extents);
        }

        /// <summary>
        /// スプライトの描画
        /// </summary>
        void SpriteRenderer::Draw()
        {
            if (!m_pSprite || !m_pTransform)
            {
                return;
            }

            // 描画前の処理
            BeforeDraw();

            Render::RenderSystem::GetDeviceContext()->Draw(m_pSprite->GetBufferDesc().vertexCount,  // 頂点数
                                                        0);
        }

        /// <summary>
        /// スプライトのセット
        /// </summary>
        /// <param name="sprite">スプライトのポインタ</param>
        void SpriteRenderer::SetSprite(my::observer_ptr<const Graphics::Assets::Sprite> sprite)
        {
            if (!sprite)
            {
                return;
            }

            m_pSprite = sprite;
        }

        /// <summary>
        /// スプライトのカラーを設定
        /// </summary>
        /// <param name="r">赤成分</param>
        /// <param name="g">緑成分</param>
        /// <param name="b">青成分</param>
        /// <param name="a">アルファ成分</param>
        void SpriteRenderer::SetColor(float r, float g, float b, float a) {}

        /// <summary>
        /// 描画前の処理をする内部関数
        /// </summary>
        void SpriteRenderer::BeforeDraw()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // UVの更新
            UpdateUVCoord();

            // --- ワールドの行列と逆転置行列を定数バッファに書き込む ---
            DSMath::Matrix world    = m_pTransform->GetWorldMatrix(true);
            DSMath::Matrix worldInv = m_pTransform->GetWorldMatrix(false).Invert();
            DSMath::Matrix data[2]  = {world, worldInv};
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
            m_uvMatrix *=
                DSMath::Matrix::CreateTranslation(static_cast<float>(uIndex), static_cast<float>(vIndex), 0.0f)
                    .Transpose();
        }
    }  // namespace Component
}  // namespace Game