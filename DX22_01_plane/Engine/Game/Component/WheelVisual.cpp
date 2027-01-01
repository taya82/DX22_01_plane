//インクルード=================================================
#include "WheelVisual.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string_view>

#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/TitleCar.h"
#include "MeshRenderer.h"
#include "Rigidbody.h"
#include "Transform.h"
#include "Wheel.h"
#include "WheelCollider.h"

// API
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        namespace
        {
            // 車輪とアームのノードは車両と同じ順序（前右・後右・前左・後左）で対応させる。
            constexpr std::array<std::string_view, Math::CarSteering::WHEEL_COUNT> WHEEL_NODE_NAMES = {"obj_103", "obj_2", "obj_104", "obj_0"};
            constexpr std::array<std::string_view, Math::CarSteering::WHEEL_COUNT> ARM_NODE_NAMES   = {"obj_5", "obj_3", "obj_4", "obj_1"};
        }  // namespace

        /// <summary>
        /// 操舵角と車輪を参照する車両、剛体、車体のレンダラーを取得する。
        /// </summary>
        void WheelVisual::OnAwake()
        {
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);
            m_armNodeIndices.fill(INVALID_NODE_INDEX);
            if (!m_owner->GetTypeInfo().is_derived_from(Game::Object::Car::s_typeInfo))
            {
                return;
            }

            m_pCar          = static_cast<const Game::Object::Car*>(m_owner.get());
            m_pMeshRenderer = m_owner->FindComponent<MeshRenderer>();

            // タイトルの走り込みと自動前進では、車体の旋回に合わせて前輪を切らない。
            if (!m_owner->GetTypeInfo().is_derived_from(Game::Object::TitleCar::s_typeInfo))
            {
                m_pRigidbody = m_owner->FindComponent<Rigidbody>();
            }
        }

        /// <summary>
        /// 再有効化後に無効化前の操舵角を持ち越さないようにする。
        /// </summary>
        void WheelVisual::OnDisable()
        {
            ResetVisualSteering();
        }

        /// <summary>
        /// 車両、剛体、レンダラーへの参照を解放する。
        /// </summary>
        void WheelVisual::OnDestroy()
        {
            Deactivation();
            m_pMeshRenderer.reset();
            m_pRigidbody.reset();
            m_pCar.reset();
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);
            m_armNodeIndices.fill(INVALID_NODE_INDEX);
            CarComponent::OnDestroy();
        }

        /// <summary>
        /// サスペンションの接地判定後、車輪による横速度補正前の車速で操舵角を補間する。
        /// </summary>
        void WheelVisual::FixedUpdate()
        {
            if (!m_pCar || !m_pCar->GetTransform() || !m_pRigidbody || !m_pRigidbody->IsActiveInHierarchy())
            {
                return;
            }

            UpdateVisualSteering(Utility::Timer::FIXED_DELTA_TIME);
        }

        /// <summary>
        /// コライダーの位置と描画用の操舵角、タイヤの自転をモデルへ反映する。
        /// </summary>
        void WheelVisual::LateUpdate()
        {
            if (!m_pCar || !m_pCar->GetTransform() || !m_pMeshRenderer)
            {
                return;
            }

            const auto transform      = m_pCar->GetTransform();
            const auto bodyMatrix     = DSMath::Matrix::CreateFromQuaternion(transform->GetRotationQuaternion())
                                        * DSMath::Matrix::CreateTranslation(transform->GetPosition());
            const auto steeringAngles = Math::CarSteering::CalculateSteeringAngles(m_visualSteeringAngle);
            const auto& wheels        = m_pCar->GetWheels();
            for (std::size_t i = 0; i < wheels.size(); ++i)
            {
                if (!wheels[i] || !wheels[i]->GetCollider() || m_wheelNodeIndices[i] == INVALID_NODE_INDEX)
                {
                    continue;
                }

                // コライダーからは車輪の中心位置だけを取得し、自転や操舵はアームへ渡さない。
                const auto wheelCenter = wheels[i]->GetCollider()->GetLocalMatrix().Translation();
                UpdateArmVisual(i, wheelCenter, bodyMatrix);

                const auto spin = DSMath::Matrix::CreateRotationX(wheels[i]->GetState().rotationAngle);
                auto wheelLocal = DSMath::Matrix::CreateRotationY(steeringAngles[i]);
                wheelLocal.Translation(wheelCenter);
                m_pMeshRenderer->SetNodeWorldMatrix(m_wheelNodeIndices[i], m_wheelMeshToBody[i] * spin * wheelLocal * bodyMatrix);
            }
        }

        /// <summary>
        /// 再配置時に描画用の操舵角を中央に戻す。
        /// </summary>
        void WheelVisual::OnVehicleReset()
        {
            ResetVisualSteering();
        }

        /// <summary>
        /// 現在のモデルから車輪とアームのノードおよび補正行列を取得する。
        /// </summary>
        void WheelVisual::OnVehicleModelChanged()
        {
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);
            m_armNodeIndices.fill(INVALID_NODE_INDEX);
            if (!m_pCar || !m_pCar->GetTransform() || !m_pMeshRenderer)
            {
                return;
            }

            const float modelScale = m_pCar->GetTransform()->GetScale().x;
            if (!std::isfinite(modelScale) || modelScale <= 0.0f)
            {
                return;
            }

            const auto scale = DSMath::Matrix::CreateScale(modelScale);
            RefreshWheelNodes(scale);
            RefreshArmNodes(scale);
        }

        /// <summary>
        /// 車体の前後速度と旋回角速度から、描画用の前輪の舵角を求める。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void WheelVisual::UpdateVisualSteering(float deltaTime)
        {
            constexpr float BLEND_START_SPEED = 0.5f;   // 実際の旋回を反映し始める速度 [m/s]
            constexpr float BLEND_END_SPEED   = 2.0f;   // 実際の旋回だけで舵角を決める速度 [m/s]
            constexpr float RESPONSE_TIME     = 0.05f;  // 旋回角速度の細かな変動を抑える応答時間 [秒]

            const auto transform      = m_pCar->GetTransform();
            const float steeringAngle = m_pCar->GetWheelSteeringAngle();
            const float forwardSpeed  = m_pRigidbody->GetVelocity().Dot(transform->GetForward());
            const float yawRate       = m_pRigidbody->GetAngularVelocity().Dot(transform->GetUp());
            const bool grounded       = m_pCar->CountGroundedWheels() > 0;

            // 停車中や空中では入力に従い、走り出したら実際の旋回に滑らかに切り替える。
            float targetAngle = steeringAngle;
            const float speed = std::abs(forwardSpeed);
            if (grounded && std::isfinite(speed) && std::isfinite(yawRate) && speed > BLEND_START_SPEED)
            {
                // 後退時は旋回方向を反転し、内輪の位置での前後速度から舵角を逆算する。
                const float turnRate    = forwardSpeed < 0.0f ? -yawRate : yawRate;
                const float innerWheelX = turnRate >= 0.0f ? Math::CarSteering::RIGHT_AXLE : Math::CarSteering::LEFT_AXLE;
                const float innerSpeed  = speed - innerWheelX * turnRate;
                const float angle       = std::atan2((Math::CarSteering::FRONT_AXLE - Math::CarSteering::REAR_AXLE) * turnRate, innerSpeed);
                const float maxAngle    = DirectX::XMConvertToRadians(Math::CarSteering::MAX_STEERING_DEGREES);
                const float blend       = std::clamp((speed - BLEND_START_SPEED) / (BLEND_END_SPEED - BLEND_START_SPEED), 0.0f, 1.0f);
                targetAngle             = std::lerp(steeringAngle, std::clamp(angle, -maxAngle, maxAngle), blend);
            }

            m_visualSteeringAngle = std::lerp(m_visualSteeringAngle, targetAngle, deltaTime / (RESPONSE_TIME + deltaTime));
        }

        /// <summary>
        /// 補間中の描画用の操舵角を初期化する。
        /// </summary>
        void WheelVisual::ResetVisualSteering()
        {
            m_visualSteeringAngle = 0.0f;
        }

        /// <summary>
        /// 車輪ノードのインデックスと、タイヤ中心への位置・サイズ補正を取得する内部関数
        /// </summary>
        /// <param name="scale">モデルの座標を車体の実寸に変換する行列</param>
        void WheelVisual::RefreshWheelNodes(const DSMath::Matrix& scale)
        {
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const auto nodeIndex = m_pMeshRenderer->FindNodeIndex(WHEEL_NODE_NAMES[i]);
                if (!nodeIndex)
                {
                    std::cout << "車輪のノードが見つかりません: " << WHEEL_NODE_NAMES[i] << std::endl;
                    continue;
                }

                const auto initial = m_pMeshRenderer->GetNodeInitialModelMatrix(*nodeIndex);
                const auto bounds  = m_pMeshRenderer->GetNodeLocalBounds(*nodeIndex);
                if (!initial || !bounds)
                {
                    continue;
                }

                m_wheelNodeIndices[i] = *nodeIndex;
                m_wheelMeshToBody[i]  = *initial * scale;
                // モデルの原点ではなく、車輪形状の中心をコライダーの中心に合わせる。
                m_wheelMeshToBody[i].Translation(-DSMath::Vector3::TransformNormal(bounds->center, m_wheelMeshToBody[i]));
                m_pMeshRenderer->SetNodeLocalMatrix(*nodeIndex, DSMath::Matrix::Identity);
            }
        }

        /// <summary>
        /// アームの初期行列、根元の支点、車輪中心へ向かう初期角度を保存する内部関数
        /// </summary>
        /// <param name="scale">モデルの座標を車体の実寸に変換する行列</param>
        void WheelVisual::RefreshArmNodes(const DSMath::Matrix& scale)
        {
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                // 対応する車輪が未登録ならスキップする。
                if (m_wheelNodeIndices[i] == INVALID_NODE_INDEX)
                {
                    continue;
                }

                // 名前からアームのノードを検索する。
                const auto armIndex = m_pMeshRenderer->FindNodeIndex(ARM_NODE_NAMES[i]);

                if (!armIndex)
                {
                    std::cout << "アームのノードが見つかりません: " << ARM_NODE_NAMES[i] << std::endl;
                    continue;
                }

                // アームと車輪の初期変換、および車輪のローカル空間での境界情報を取得する。
                const auto armInitial   = m_pMeshRenderer->GetNodeInitialModelMatrix(*armIndex);
                const auto wheelInitial = m_pMeshRenderer->GetNodeInitialModelMatrix(m_wheelNodeIndices[i]);
                const auto wheelBounds  = m_pMeshRenderer->GetNodeLocalBounds(m_wheelNodeIndices[i]);

                if (!armInitial || !wheelInitial || !wheelBounds)
                {
                    continue;
                }

                // アームの初期変換にモデルのスケールを反映する。
                const auto armToBody = *armInitial * scale;

                // アームの原点を回転支点として取得する。
                // モデル側で原点を根元の接続中心へ移しておく必要がある。
                const auto pivot = armToBody.Translation();

                // 車輪の境界中心を、支点と同じ車体ローカル座標へ変換する。
                const auto wheelCenter = DSMath::Vector3::Transform(wheelBounds->center, *wheelInitial * scale);

                // 支点から車輪中心へ向かう方向を求める。
                // Z軸まわりに回転させるため、角度の計算にはX・Y成分を使用する。
                const auto direction      = wheelCenter - pivot;
                const float lengthSquared = direction.x * direction.x + direction.y * direction.y;

                // XY平面上の距離がほぼゼロ、または不正な場合は角度を計算しない。
                if (!std::isfinite(lengthSquared) || lengthSquared <= 1.0e-8f)
                {
                    continue;
                }

                // 毎フレームの追従処理で使用する初期状態を保存する。
                // 現在の角度と初期角度との差分を、アームの回転として適用する。
                m_armNodeIndices[i]   = *armIndex;
                m_armMeshToBody[i]    = armToBody;
                m_armPivots[i]        = pivot;
                m_armInitialAngles[i] = std::atan2(direction.y, direction.x);

                // ノードに設定するローカル行列を単位行列へ戻す。
                // 追従時の最終的な配置は、SetNodeWorldMatrix()で設定する。
                m_pMeshRenderer->SetNodeLocalMatrix(*armIndex, DSMath::Matrix::Identity);
            }
        }

        /// <summary>
        /// アームの視覚的更新を行う内部関数
        /// </summary>
        /// <param name="index">車輪のインデックス</param>
        /// <param name="wheelCenter">車輪の中心位置</param>
        /// <param name="bodyMatrix">車体のワールド行列</param>
        void WheelVisual::UpdateArmVisual(std::size_t index, const DSMath::Vector3& wheelCenter, const DSMath::Matrix& bodyMatrix)
        {
            // アームのノードが未登録なら更新しない。
            if (m_armNodeIndices[index] == INVALID_NODE_INDEX)
            {
                return;
            }

            // 車体ローカル座標で、固定された支点から現在の車輪中心への方向を求める。
            const auto& pivot    = m_armPivots[index];
            const auto direction = wheelCenter - pivot;

            // Z軸まわりに回転させるため、XY平面上の距離を確認する。
            const float lengthSquared = direction.x * direction.x + direction.y * direction.y;

            // 距離がほぼゼロ、または不正な場合は角度を計算しない。
            if (!std::isfinite(lengthSquared) || lengthSquared <= 1.0e-8f)
            {
                return;
            }

            // 支点から車輪中心へ向かう現在の角度と、初期角度との差分を求める。
            const float angle = std::atan2(direction.y, direction.x) - m_armInitialAngles[index];

            // 行ベクトルの規約に従い、左から順番に変換する。
            // 初期配置 → 支点を原点へ移動 → Z軸まわりに回転 → 支点へ戻す → ワールド座標へ変換。
            // 回転の前後で支点を移動させることで、根元を固定したままアームを動かす。
            const auto armWorld = m_armMeshToBody[index] * DSMath::Matrix::CreateTranslation(-pivot) * DSMath::Matrix::CreateRotationZ(angle)
                                  * DSMath::Matrix::CreateTranslation(pivot) * bodyMatrix;

            // 計算したワールド行列を、アームの描画へ反映する。
            m_pMeshRenderer->SetNodeWorldMatrix(m_armNodeIndices[index], armWorld);
        }
    }  // namespace Component
}  // namespace Game
