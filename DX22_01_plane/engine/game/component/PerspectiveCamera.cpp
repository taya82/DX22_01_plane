//インクルード=================================================
#include "PerspectiveCamera.h"

#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Window/Window.h"
#include "Transform.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// カメラの初期位置を設定
        /// </summary>
        void PerspectiveCamera::OnAwake()
        {
            Camera::OnAwake();
        }

        /// <summary>
        /// <para>カメラを適応する</para>
        /// <para>透視投影の適用</para>
        /// <para>ビュー行列とプロジェクション行列の設定、およびカメラ位置の更新を行う</para>
        /// </summary>
        void PerspectiveCamera::Adapt()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // ビュー変換後列作成
            Common::Math::Vector3 up = Common::Math::Vector3(0.0f, 1.0f, 0.0f);

            m_viewMatrix = DirectX::XMMatrixLookAtLH(m_pTransform->GetPosition(), m_lookAt, up);  //左手系

            const float fieldOfView = DirectX::XMConvertToRadians(m_verticalFovDeg);

            float aspectRatio = static_cast<float>(System::Window::GetWidth()) / static_cast<float>(System::Window::GetHeight());  // アスペクト比
            float nearPlane   = 0.5f;                                                                                              // ニアクリップ
            float farPlane    = 5000.0f;                                                                                           // ファークリップ

            //プロジェクション行列の生成
            m_projectionMatrix = DirectX::XMMatrixPerspectiveFovLH(fieldOfView, aspectRatio, nearPlane,
                                                                   farPlane);  //左手系

            Common::Math::Matrix data[2] = {m_viewMatrix.Transpose(), m_projectionMatrix.Transpose()};
            BufferWriter::WriteBuffer("ViewProjectionBuffer", data);

            // カメラ位置を定数バッファに書き込む
            CameraBufferData posData;
            posData.position = m_pTransform->GetPosition();
            BufferWriter::WriteBuffer("CameraBuffer", posData);

            // 透視投影用のカリング領域の計算・更新
            // プロジェクション行列から視錐台を作成
            m_frustum = DirectX::BoundingFrustum(m_projectionMatrix);

            // ビュー行列の逆行列を使って、ワールド空間へ変換
            Common::Math::Matrix viewInverse = m_viewMatrix.Invert();
            m_frustum.Transform(m_frustum, viewInverse);
        }

        /// <summary>
        /// 透視投影に使う垂直視野角を度単位で設定する
        /// </summary>
        void PerspectiveCamera::SetVerticalFovDegrees(float degrees)
        {
            if (std::isfinite(degrees))
            {
                m_verticalFovDeg = std::clamp(degrees, 1.0f, 179.0f);
            }
        }
    }  // namespace Component
}  // namespace Game