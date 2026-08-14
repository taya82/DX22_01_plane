#include "SuspensionComponent.h"

#include "Rigidbody.h"
#include "Transform.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// サスペンションの設定値を受け取り、コンポーネントを初期化する
        /// </summary>
        /// <param name="settings">サスペンションホイールの設定配列</param>
        SuspensionComponent::SuspensionComponent(const SettingsArray& settings) :
            m_settings(settings)
        {
            // 設定値の妥当性をチェックし、必要に応じて補正する
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                auto& wheel = m_settings[i];
                wheel.restLength          = (std::max)(wheel.restLength, 0.0f);
                wheel.wheelRadius         = (std::max)(wheel.wheelRadius, 0.0f);
                wheel.springStiffness     = (std::max)(wheel.springStiffness, 0.0f);
                wheel.damperCoefficient   = (std::max)(wheel.damperCoefficient, 0.0f);
                wheel.maxForce            = (std::max)(wheel.maxForce, 0.0f);
                m_states[i].currentLength = wheel.restLength;
            }
        }

        /// <summary>
        /// コンポーネントの初期化
        /// </summary>
        void SuspensionComponent::Initialize()
        {
            if (!m_owner)
            {
                return;
            }

            m_pTransform = m_owner->transform();
            m_pRigidbody = m_owner->FindComponent<Rigidbody>();
        }

        /// <summary>
        /// サスペンションの物理計算を行う
        /// </summary>
        void SuspensionComponent::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !m_pRigidbody->pxRigidDynamic())
            {
                return;
            }

            // サスペンションの伸縮方向として、車体ローカルの上方向を取得
            DSMath::Vector3 up = m_pTransform->up();
            if (up.LengthSquared() <= 0.000001f)
            {
                return;
            }
            up.Normalize();

            // レイを飛ばす方向はサスペンションの伸びる方向、つまり車体の下方向とする。
            const DSMath::Vector3 down = -up;

            // 各輪のローカル取付位置をワールド座標へ変換するため、現在の車体位置と回転を取得
            const DSMath::Vector3 bodyPosition = m_pTransform->position();
            const DSMath::Quaternion bodyRotation = m_pTransform->rotationQuaternion();

            // 4輪それぞれを独立したサスペンションとして計算する。
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const SuspensionWheelSettings& settings = m_settings[i];
                SuspensionWheelState& state              = m_states[i];

                // この固定フレームのレイキャスト結果を書き込む前に、
                // 非接地かつサスペンションが自然長まで伸びた状態へリセットする。
                state.grounded     = false;
                state.currentLength = settings.restLength;
                state.compression   = 0.0f;
                state.hitNormal     = up;

                // 車体ローカル座標で設定されたサスペンション取付位置を、車体の現在位置と回転を使ってワールド座標へ変換
                const DSMath::Vector3 anchorWorld =
                    bodyPosition + DSMath::Vector3::Transform(settings.localAnchor, bodyRotation);

                // レイは「サスペンション自然長 + タイヤ半径」だけ下方向へ飛ばす
                // ヒットしなかった場合に備え、仮のヒット位置をレイ終端へ設定
                const float rayLength = settings.restLength + settings.wheelRadius;
                state.hitPosition     = anchorWorld + down * rayLength;

                // 車自身のColliderへレイが当たらないよう、自分のPhysX剛体を除外対象として地面を検索
                const auto hit = API::Physics().Raycast(
                    anchorWorld,
                    down,
                    rayLength,
                    m_pRigidbody->pxRigidDynamic());
                if (!hit)
                {
                    // 地面がレイの範囲内にないため、この輪から支持力は発生させない
                    continue;
                }

                // 地面に当たった位置・法線を、この輪の接地状態として保存する
                state.grounded      = true;
                state.hitPosition   = hit->position;
                state.hitNormal     = hit->normal;

                // レイ距離は取付位置から地面までの距離なので、タイヤ半径を引いて
                // 「取付位置からタイヤ中心まで」の現在のサスペンション長を求める
                // 0～自然長に制限し、負の長さや自然長以上の伸びを防ぐ
                state.currentLength = std::clamp(
                    hit->distance - settings.wheelRadius,
                    0.0f,
                    settings.restLength);

                // 圧縮量 x = 自然長 - 現在長
                // 自然長のときは0、地面に押し込まれるほど正の値が大きくなる
                state.compression = settings.restLength - state.currentLength;

                // 剛体の並進速度と回転速度を含めた、サスペンション取付位置の速度を取得
                // その速度をup方向へ射影し、サスペンション軸方向の速度だけを取り出す
                const DSMath::Vector3 pointVelocity = m_pRigidbody->velocityAtPosition(anchorWorld);
                const float velocityAlongUp         = pointVelocity.Dot(up);

                // フックの法則と減衰力から支持力を求める
                //   F = kx - cv
                //   k: ばね定数、x: 圧縮量、c: ダンパー係数、v: 軸方向速度
                // 下限を0にして地面を引っ張る力を防ぎ、上限で過大な力を抑える
                const float forceMagnitude = std::clamp(
                    settings.springStiffness * state.compression
                        - settings.damperCoefficient * velocityAlongUp,
                    0.0f,
                    settings.maxForce);

                if (forceMagnitude > 0.0f)
                {
                    // 計算した支持力を車体のup方向へ向け、重心ではなく、この輪のローカル取付位置へ加える
                    // 作用点が重心から離れているため、上下移動だけでなくロールやピッチも発生する
                    m_pRigidbody->AddForceAtLocalPosition(
                        up * forceMagnitude,
                        settings.localAnchor);
                }
            }
        }
    }  // namespace Component
}  // namespace Game
