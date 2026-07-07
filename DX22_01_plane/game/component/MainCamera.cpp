//インクルード=================================================
#include "MainCamera.h"

#include "BufferWriter.h"
#include "Transform.h"
#include "system/Window.h"

//API
#include "api/InputManagerAPI.h"
#include "api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        MainCamera::MainCamera() :
            m_targetDirection(0.0f),
            m_isBonnetView(false)
        {}

        /// <summary>
        /// カメラの初期位置を設定
        /// </summary>
        void MainCamera::Initialize()
        {
            Camera::Initialize();

            m_pTransform->SetPosition(DSMath::Vector3(0.0f, 20.0f, 0.0f));
        }

        /// <summary>
        /// <para>カメラの位置を更新する</para>
        /// <para>TPS視点とボンネット視点の切り替えと、TPS視点の追従処理を行う</para>
        /// </summary>
        void MainCamera::LateUpdate()
        {
            float dt = API::Timer().deltaTime();

            SetLookAt(m_targetTransform->position());
            SetTargetAngle(m_targetTransform->rotation().y);

            // ---------------------------------------------------------
            // 定数・設定値の定義
            // ---------------------------------------------------------
            // TPS視点の設定
            constexpr float TPS_DISTANCE = 45.0f;  // 車からの距離
            constexpr float TPS_HEIGHT   = 20.0f;  // カメラの高さ
            constexpr float FOLLOW_SPEED = 6.0f;   // 追従速度

            // ボンネット視点の設定
            constexpr float BONNET_OFFSET_FWD = 5.5f;   // 前後位置
            constexpr float BONNET_OFFSET_UP  = 11.0f;  // 高さ

            // ---------------------------------------------------------
            // 計算用ヘルパー (TPSの理想位置を計算するラムダ式)
            // ---------------------------------------------------------
            // 「視点切り替え時」と「毎フレームの更新」の両方で同じ計算を使うため共通化
            auto GetTPSIdealPosition = [&](const DSMath::Vector3& targetPos, float direction)
            {
                DSMath::Vector3 pos = targetPos;
                pos.x -= sin(direction) * TPS_DISTANCE;
                pos.z -= cos(direction) * TPS_DISTANCE;
                pos.y += TPS_HEIGHT;
                return pos;
            };

            // ---------------------------------------------------------
            // 入力処理 (視点切り替え)
            // ---------------------------------------------------------
            if (API::Input().GetKeyTrigger(VK_J))
            {
                m_isBonnetView = !m_isBonnetView;  // トグル切り替え

                // TPSに戻った瞬間だけ、カメラを理想位置にワープさせる（Lerpキャンセル）
                if (!m_isBonnetView)
                {
                    auto pos = GetTPSIdealPosition(m_lookAt, m_targetDirection);
                    m_pTransform->SetPosition(pos);
                }
            }

            // ---------------------------------------------------------
            // 視点ごとの位置更新
            // ---------------------------------------------------------
            if (m_isBonnetView)
            {
                // === ボンネット視点 (固定) ===
                DSMath::Vector3 pos = m_lookAt;
                pos.x += sin(m_targetDirection) * BONNET_OFFSET_FWD;
                pos.z += cos(m_targetDirection) * BONNET_OFFSET_FWD;
                pos.y += BONNET_OFFSET_UP;

                m_pTransform->SetPosition(pos);
            }
            else
            {
                // === TPS視点 (追従 + 距離補正) ===

                //  Lerpで滑らかに移動
                DSMath::Vector3 idealPos = GetTPSIdealPosition(m_lookAt, m_targetDirection);
                DSMath::Vector3 pos      = DSMath::Vector3::Lerp(m_pTransform->position(), idealPos, FOLLOW_SPEED * dt);
                m_pTransform->SetPosition(pos);

                // 距離の強制補正
                // 車から離れすぎないように、水平距離を強制的に一定に保つ
                DSMath::Vector3 vToCam = m_pTransform->position() - m_lookAt;

                // 高さは維持して、水平距離だけを補正するために退避
                float currentY = m_pTransform->position().y;
                vToCam.y       = 0.0f;

                if (vToCam.LengthSquared() > 0.001f)
                {
                    vToCam.Normalize();
                    vToCam *= TPS_DISTANCE;  // 正しい距離に引き伸ばす

                    m_pTransform->SetPosition(m_lookAt.x + vToCam.x, currentY, m_lookAt.z + vToCam.z);
                }
            }
        }

        /// <summary>
        /// <para>シーン開始前の処理を行う</para>
        /// <para>透視投影の適用</para>
        /// <para>ビュー行列とプロジェクション行列の設定、およびカメラ位置の更新を行う</para>
        /// </summary>
        void MainCamera::BeginScene()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // ビュー変換後列作成
            DSMath::Vector3 up = DSMath::Vector3(0.0f, 1.0f, 0.0f);
            DSMath::Vector3 lookAtTarget;

            if (m_isBonnetView)
            {
                // 【ボンネット視点】
                // 車の中心を見ると後ろを向いてしまうので、「進行方向の遠く」を見る
                constexpr float VIEW_DISTANCE = 1000.0f;  // ずっと先

                lookAtTarget = m_pTransform->position();                   // カメラの位置から
                lookAtTarget.x += sin(m_targetDirection) * VIEW_DISTANCE;  // 前方へ伸ばす
                lookAtTarget.z += cos(m_targetDirection) * VIEW_DISTANCE;

                // 水平線を見るために高さを合わせる
                lookAtTarget.y = m_pTransform->position().y;
            }
            else
            {
                // 【TPS視点】
                // 車の中心（m_lookAt）より高い場所を見る
                lookAtTarget = m_lookAt;
                lookAtTarget.y += 15.0f;
            }

            m_viewMatrix = DirectX::XMMatrixLookAtLH(m_pTransform->position(), lookAtTarget, up);  //左手系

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