//インクルード=================================================
#include "PerspectiveCamera.h"

#include "Transform.h"
#include "engine/BufferWriter.h"
#include "engine/system/Window.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// カメラの初期位置を設定
        /// </summary>
        void PerspectiveCamera::Initialize()
        {
            Camera::Initialize();
        }

        /// <summary>
        /// <para>シーン開始前の処理を行う</para>
        /// <para>透視投影の適用</para>
        /// <para>ビュー行列とプロジェクション行列の設定、およびカメラ位置の更新を行う</para>
        /// </summary>
        void PerspectiveCamera::BeginScene()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // ビュー変換後列作成
            DSMath::Vector3 up = DSMath::Vector3(0.0f, 1.0f, 0.0f);

            m_viewMatrix = DirectX::XMMatrixLookAtLH(m_pTransform->position(), m_lookAt, up);  //左手系

            constexpr float fieldOfView = DirectX::XMConvertToRadians(55.0f);  // 視野角

            float aspectRatio = static_cast<float>(System::Window::width())
                                / static_cast<float>(System::Window::height());  // アスペクト比
            float nearPlane = 1.0f;                                              // ニアクリップ
            float farPlane  = 2000.0f;                                           // ファークリップ

            //プロジェクション行列の生成
            m_projectionMatrix = DirectX::XMMatrixPerspectiveFovLH(fieldOfView,
                                                                   aspectRatio,
                                                                   nearPlane,
                                                                   farPlane);  //左手系

            DSMath::Matrix data[2] = {m_viewMatrix.Transpose(), m_projectionMatrix.Transpose()};
            BufferWriter::WriteBuffer("ViewProjectionBuffer", data);

            // カメラ位置を定数バッファに書き込む
            CameraBufferData posData;
            posData.position = m_pTransform->position();
            BufferWriter::WriteBuffer("CameraBuffer", posData);

            // 透視投影用のカリング領域の計算・更新
            // プロジェクション行列から視錐台を作成
            m_frustum = DirectX::BoundingFrustum(m_projectionMatrix);

            // ビュー行列の逆行列を使って、ワールド空間へ変換
            DSMath::Matrix viewInverse = m_viewMatrix.Invert();
            m_frustum.Transform(m_frustum, viewInverse);
        }
    }  // namespace Component
}  // namespace Game