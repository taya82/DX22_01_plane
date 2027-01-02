//インクルード=================================================
#include "OrthographicCamera.h"

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Window/Window.h"
#include "Transform.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// カメラの初期化
        /// </summary>
        void OrthographicCamera::OnAwake()
        {
            Camera::OnAwake();
        }

        /// <summary>
        /// <para>カメラを適応する</para>
        /// <para>平行投影の適用</para>
        /// <para>ビュー行列とプロジェクション行列の設定</para>
        /// </summary>
        void OrthographicCamera::Adapt()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // ビュー変換後列作成
            Common::Math::Vector3 pos = {0.0f, 0.0f, -10.0f};
            Common::Math::Vector3 tgt = {0.0f, 0.0f, 1.0f};
            Common::Math::Vector3 up  = Common::Math::Vector3(0.0f, 1.0f, 0.0f);
            m_viewMatrix              = DirectX::XMMatrixLookAtLH(pos, tgt, up);  //左手系

            float nearPlane = 1.0f;     // ニアクリップ
            float farPlane  = 1000.0f;  // ファークリップ

            float width  = static_cast<float>(System::Window::GetWidth());
            float height = static_cast<float>(System::Window::GetHeight());

            //プロジェクション行列の生成
            m_projectionMatrix = DirectX::XMMatrixOrthographicLH(width, height, nearPlane,
                                                                 farPlane);  //左手系

            Common::Math::Matrix data[2] = {m_viewMatrix.Transpose(), m_projectionMatrix.Transpose()};
            BufferWriter::WriteBuffer("ViewProjectionBuffer", data);

            // --- 平行投影用のカリング領域の計算・更新 ---

            // ローカル空間でのカメラの箱の中心とサイズ
            Common::Math::Vector3 center(0.0f, 0.0f, (nearPlane + farPlane) * 0.5f);
            Common::Math::Vector3 extents(width * 0.5f, height * 0.5f, (farPlane - nearPlane) * 0.5f);

            DirectX::BoundingOrientedBox localBox(center, extents, Common::Math::Quaternion::Identity);

            // ビュー行列の逆行列を使って、ワールド空間へ変換
            Common::Math::Matrix viewInverse = m_viewMatrix.Invert();
            localBox.Transform(m_orthoBox, viewInverse);
        }
    }  // namespace Component
}  // namespace Game