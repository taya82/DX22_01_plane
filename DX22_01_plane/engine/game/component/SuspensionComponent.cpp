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
        SuspensionComponent::SuspensionComponent(const SettingsArray& settings,
                                                 const AntiRollSettings& antiRollSettings) :
            m_settings(settings),
            m_antiRollSettings(antiRollSettings)
        {
            // 設定値の妥当性をチェックし、必要に応じて補正する
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                auto& wheel = m_settings[i];
                wheel.restLength          = (std::max)(wheel.restLength, 0.0f);
                wheel.wheelRadius         = (std::max)(wheel.wheelRadius, 0.0f);
                wheel.springStiffness     = (std::max)(wheel.springStiffness, 0.0f);
                wheel.compressionDamperCoefficient =
                    (std::max)(wheel.compressionDamperCoefficient, 0.0f);
                wheel.reboundDamperCoefficient =
                    (std::max)(wheel.reboundDamperCoefficient, 0.0f);
                // 1.0ではバンプストップ区間の幅が0になるため、1.0未満に制限する
                wheel.bumpStopStartRatio = std::clamp(wheel.bumpStopStartRatio, 0.0f, 0.999f);
                wheel.bumpStopMaxForce   = (std::max)(wheel.bumpStopMaxForce, 0.0f);
                wheel.maxForce           = (std::max)(wheel.maxForce, 0.0f);
                m_states[i].currentLength = wheel.restLength;
            }

            m_antiRollSettings.frontStiffness =
                (std::max)(m_antiRollSettings.frontStiffness, 0.0f);
            m_antiRollSettings.rearStiffness =
                (std::max)(m_antiRollSettings.rearStiffness, 0.0f);
            m_antiRollSettings.maxForce =
                (std::max)(m_antiRollSettings.maxForce, 0.0f);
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

                // 圧縮量を自然長で割り、0～1の圧縮率へ変換する
                // 自然長が0の場合は0除算を避けるため、圧縮率を0のままにする
                float compressionRatio = 0.0f;
                if (settings.restLength > 0.0001f)
                {
                    compressionRatio = std::clamp(
                        state.compression / settings.restLength,
                        0.0f,
                        1.0f);
                }

                // 指定した圧縮率を超えた区間だけ、バンプストップの進行度を0～1で求める
                // 二乗することで、効き始めは滑らかで、完全圧縮へ近づくほど急激に硬くなる
                const float bumpStopRange = 1.0f - settings.bumpStopStartRatio;
                const float bumpStopProgress = std::clamp(
                    (compressionRatio - settings.bumpStopStartRatio) / bumpStopRange,
                    0.0f,
                    1.0f);
                const float bumpStopForce =
                    settings.bumpStopMaxForce * bumpStopProgress * bumpStopProgress;

                // 通常の線形ばね力 kx に、終端付近だけ働く非線形な
                // バンプストップ力を加えて、サスペンションの底突きを防ぐ
                const float springForce =
                    settings.springStiffness * state.compression + bumpStopForce;

                // 剛体の並進速度と回転速度を含めた、サスペンション取付位置の速度を取得
                // その速度をup方向へ射影し、サスペンション軸方向の速度だけを取り出す
                const DSMath::Vector3 pointVelocity = m_pRigidbody->velocityAtPosition(anchorWorld);
                const float velocityAlongUp         = pointVelocity.Dot(up);

                // up方向速度の符号を反転し、正なら縮み、負なら伸びを表す速度にする
                const float compressionVelocity = -velocityAlongUp;

                // 縮み時と伸び時で異なるダンパー係数を選ぶ
                // 縮み側を弱めて衝撃を吸収し、伸び側を強めて跳ね返りを抑える
                const float damperCoefficient =
                    compressionVelocity >= 0.0f
                        ? settings.compressionDamperCoefficient
                        : settings.reboundDamperCoefficient;
                const float damperForce = damperCoefficient * compressionVelocity;

                // 非線形ばね力と非対称ダンパー力を合成して最終的な支持力を求める
                //   F = (kx + F_bump) + cv_compression
                // 下限を0にして地面を引っ張る力を防ぎ、上限で過大な力を抑える
                const float forceMagnitude = std::clamp(
                    springForce + damperForce,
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

            // 4輪すべての接地状態と圧縮量が更新された後で、
            // 前後アクスルごとに左右ストローク差を使った復元力を加える。
            // 車輪順は「前右、後右、前左、後左」。
            ApplyAntiRollForce(2, 0, m_antiRollSettings.frontStiffness, up);
            ApplyAntiRollForce(3, 1, m_antiRollSettings.rearStiffness, up);
        }

        /// <summary>
        /// 左右のサスペンション圧縮量の差から、車体の傾きを戻す力を加える
        /// </summary>
        void SuspensionComponent::ApplyAntiRollForce(
            std::size_t leftWheelIndex,
            std::size_t rightWheelIndex,
            float stiffness,
            const DSMath::Vector3& up)
        {
            if (!m_pRigidbody ||
                leftWheelIndex >= WHEEL_COUNT ||
                rightWheelIndex >= WHEEL_COUNT ||
                stiffness <= 0.0f)
            {
                return;
            }

            const SuspensionWheelState& leftState  = m_states[leftWheelIndex];
            const SuspensionWheelState& rightState = m_states[rightWheelIndex];

            // レイキャストタイヤには実体となるタイヤ質量がないため、
            // 片輪が浮いている場合は不自然な下向き力を発生させない。
            if (!leftState.grounded || !rightState.grounded)
            {
                return;
            }

            // 左が多く縮んでいれば正、右が多く縮んでいれば負になる。
            const float strokeDifference = leftState.compression - rightState.compression;
            const float antiRollForce = std::clamp(
                stiffness * strokeDifference,
                -m_antiRollSettings.maxForce,
                m_antiRollSettings.maxForce);

            if (antiRollForce == 0.0f)
            {
                return;
            }

            // 左右へ等しい反対向きの力を加えることで、合計の上下力を増やさず、
            // 車体を水平へ戻すロール方向のトルクだけを発生させる。
            m_pRigidbody->AddForceAtLocalPosition(
                up * antiRollForce,
                m_settings[leftWheelIndex].localAnchor);
            m_pRigidbody->AddForceAtLocalPosition(
                -up * antiRollForce,
                m_settings[rightWheelIndex].localAnchor);
        }
    }  // namespace Component
}  // namespace Game
