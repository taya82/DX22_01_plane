//インクルード=================================================
#include "Suspension.h"

#include <PxPhysicsAPI.h>
#include <cmath>

#include "Rigidbody.h"
#include "Transform.h"
#include "WheelCollider.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/game/object/GameObject.h"
#include "engine/game/object/Wheel.h"
#include "engine/system/physics/PhysXMathConversion.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>

    #include "engine/system/debug/DebugUI.h"
#endif

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        namespace
        {
            /// <summary>
            /// ホイール設定から車軸のチューニング設定を生成する内部関数
            /// </summary>
            /// <param name="wheel">ホイール設定</param>
            /// <returns>車軸のチューニング設定</returns>
            Data::SuspensionAxleTuning MakeAxleTuning(const SuspensionWheelSettings& wheel)
            {
                Data::SuspensionAxleTuning tuning;

                tuning.springStiffness    = wheel.springStiffness;
                tuning.strokeLength       = wheel.strokeLength;
                tuning.compressionDamping = wheel.compressionDamperCoefficient;
                tuning.reboundDamping     = wheel.reboundDamperCoefficient;
                tuning.bumpStopStartRatio = wheel.bumpStopStartRatio;
                tuning.bumpStopMaxForce   = wheel.bumpStopMaxForce;
                tuning.maxForce           = wheel.maxForce;

                return tuning;
            }

            /// <summary>
            /// アンチロール設定からアンチロールのチューニング設定を生成する内部関数
            /// </summary>
            /// <param name="antiRoll">アンチロール設定</param>
            /// <returns>アンチロールのチューニング設定</returns>
            Data::SuspensionAntiRollTuning MakeAntiRollTuning(const AntiRollSettings& antiRoll)
            {
                Data::SuspensionAntiRollTuning tuning;

                tuning.frontStiffness = antiRoll.frontStiffness;
                tuning.rearStiffness  = antiRoll.rearStiffness;
                tuning.maxForce       = antiRoll.maxForce;

                return tuning;
            }
        }  // namespace

        /// <summary>
        /// サスペンションの設定値を受け取り、コンポーネントを初期化する
        /// </summary>
        /// <param name="wheels">サスペンションホイールのオブジェクト配列</param>
        /// <param name="settings">サスペンションホイールの設定配列</param>
        /// <param name="antiRollSettings">アンチロールの設定値</param>
        Suspension::Suspension(const WheelArray& wheels,
                               const SettingsArray& settings,
                               const AntiRollSettings& antiRollSettings) :
            m_wheels(wheels),
            m_settings(settings),
            m_antiRollSettings(antiRollSettings)
        {
            // 設定値の妥当性をチェックし、必要に応じて補正する
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                auto& wheel                        = m_settings[i];
                wheel.restLength                   = (std::max)(wheel.restLength, 0.0f);
                wheel.springStiffness              = (std::max)(wheel.springStiffness, 0.0f);
                wheel.strokeLength                 = std::clamp(wheel.strokeLength, 0.0f, wheel.restLength);
                wheel.compressionDamperCoefficient = (std::max)(wheel.compressionDamperCoefficient, 0.0f);
                wheel.reboundDamperCoefficient     = (std::max)(wheel.reboundDamperCoefficient, 0.0f);
                // 1.0ではバンプストップ区間の幅が0になるため、1.0未満に制限する
                wheel.bumpStopStartRatio  = std::clamp(wheel.bumpStopStartRatio, 0.0f, 0.999f);
                wheel.bumpStopMaxForce    = (std::max)(wheel.bumpStopMaxForce, 0.0f);
                wheel.maxForce            = (std::max)(wheel.maxForce, 0.0f);
                m_states[i].currentLength = wheel.restLength;
            }

            m_antiRollSettings.frontStiffness = (std::max)(m_antiRollSettings.frontStiffness, 0.0f);
            m_antiRollSettings.rearStiffness  = (std::max)(m_antiRollSettings.rearStiffness, 0.0f);
            m_antiRollSettings.maxForce       = (std::max)(m_antiRollSettings.maxForce, 0.0f);
        }

        /// <summary>
        /// コンポーネントの初期化
        /// </summary>
        void Suspension::Initialize()
        {
            if (!m_owner)
            {
                return;
            }

            m_pTransform = m_owner->GetTransform();
            m_pRigidbody = m_owner->FindComponent<Rigidbody>();
            ConfigureJoints();
            ResetWheelPoses();

#ifdef _DEBUG
            // 複数の車が存在しても登録名が衝突しないよう、BehaviourのIDを使用する。
            m_debugFunctionName = "Suspension Debug##" + std::to_string(GetId());
            System::Debug::DebugUI::RegisterDebugFunction(m_debugFunctionName,
                                                          [this]()
                                                          {
                                                              DrawDebugUI();
                                                          });
#endif
        }

        /// <summary>
        /// ジョイントを解放し、デバッグUIの登録を解除する
        /// </summary>
        void Suspension::Finalize()
        {
            for (auto*& joint : m_joints)
            {
                if (joint)
                {
                    joint->release();
                }
                joint = nullptr;
            }
            m_wheels.fill(nullptr);
#ifdef _DEBUG
            if (!m_debugFunctionName.empty())
            {
                System::Debug::DebugUI::UnregisterDebugFunction(m_debugFunctionName);
                m_debugFunctionName.clear();
            }
#endif
        }

        /// <summary>
        /// ジョイントを有効化する
        /// </summary>
        void Suspension::OnEnable()
        {
            for (auto* joint : m_joints)
            {
                if (joint)
                {
                    joint->setConstraintFlag(physx::PxConstraintFlag::eDISABLE_CONSTRAINT, false);
                }
            }
        }

        /// <summary>
        /// ジョイントを無効化する
        /// </summary>
        void Suspension::OnDisable()
        {
            for (auto* joint : m_joints)
            {
                if (joint)
                {
                    joint->setConstraintFlag(physx::PxConstraintFlag::eDISABLE_CONSTRAINT, true);
                }
            }
            for (auto& state : m_states)
            {
                state.grounded = false;
            }
        }

        /// <summary>
        /// 圧縮状態に応じてジョイントのばね・ダンパーを設定する
        /// </summary>
        void Suspension::FixedUpdate()
        {
            if (!IsReady() || !m_pRigidbody->IsActiveInHierarchy() || m_pRigidbody->IsKinematic())
            {
                return;
            }
            UpdateStates();
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const auto& settings = m_settings[i];
                auto& state          = m_states[i];
                const float speed    = m_joints[i]->getRelativeLinearVelocity().y;
                const float damping =
                    speed >= 0.0f ? settings.compressionDamperCoefficient : settings.reboundDamperCoefficient;
                const float progress = std::clamp(
                    (state.compressionRatio - settings.bumpStopStartRatio) / (1.0f - settings.bumpStopStartRatio),
                    0.0f,
                    1.0f);
                const float bumpForce = settings.bumpStopMaxForce * progress * progress;
                // driveの目標は自然長。現在の圧縮量で従来の非線形バンプ力になる剛性へ変換する。
                const float stiffness =
                    settings.springStiffness + (state.compression > 0.0001f ? bumpForce / state.compression : 0.0f);
                m_joints[i]->setDrive(physx::PxD6Drive::eY,
                                      physx::PxD6JointDrive(stiffness, damping, settings.maxForce, false));
                state.springForce = settings.springStiffness * state.compression + bumpForce;
                state.damperForce = damping * speed;
                state.suspensionForce =
                    std::clamp(state.springForce + state.damperForce, -settings.maxForce, settings.maxForce);
                state.antiRollForce = 0.0f;
                state.totalForce    = state.suspensionForce;
            }
            const auto up = m_pTransform->GetUp();
            ApplyAntiRollForce(2, 0, m_antiRollSettings.frontStiffness, up);
            ApplyAntiRollForce(3, 1, m_antiRollSettings.rearStiffness, up);
#ifdef _DEBUG
            RecordTelemetry();
#endif
        }

        /// <summary>
        /// 後処理を行う
        /// </summary>
        void Suspension::LateUpdate()
        {
            UpdateStates();
        }

        /// <summary>
        /// サスペンション設定一式を検証して反映する
        /// </summary>
        /// <param name="settings">反映するサスペンションホイールの設定配列</param>
        /// <param name="antiRollSettings">反映するアンチロールの設定値</param>
        void Suspension::ApplySettings(const SettingsArray& settings, const AntiRollSettings& antiRollSettings)
        {
            m_settings         = settings;
            m_antiRollSettings = antiRollSettings;

            for (auto& wheel : m_settings)
            {
                wheel.restLength                   = (std::max)(wheel.restLength, 0.0f);
                wheel.springStiffness              = (std::max)(wheel.springStiffness, 0.0f);
                wheel.strokeLength                 = std::clamp(wheel.strokeLength, 0.0f, wheel.restLength);
                wheel.compressionDamperCoefficient = (std::max)(wheel.compressionDamperCoefficient, 0.0f);
                wheel.reboundDamperCoefficient     = (std::max)(wheel.reboundDamperCoefficient, 0.0f);
                wheel.bumpStopStartRatio           = std::clamp(wheel.bumpStopStartRatio, 0.0f, 0.999f);
                wheel.bumpStopMaxForce             = (std::max)(wheel.bumpStopMaxForce, 0.0f);
                wheel.maxForce                     = (std::max)(wheel.maxForce, 0.0f);
            }

            m_antiRollSettings.frontStiffness = (std::max)(m_antiRollSettings.frontStiffness, 0.0f);
            m_antiRollSettings.rearStiffness  = (std::max)(m_antiRollSettings.rearStiffness, 0.0f);
            m_antiRollSettings.maxForce       = (std::max)(m_antiRollSettings.maxForce, 0.0f);
            ConfigureJoints();
            UpdateStates();
        }

        /// <summary>
        /// プレイヤー調整項目を前後の各車輪へ反映する
        /// </summary>
        /// <param name="profile">反映するサスペンションチューニングプロファイル</param>
        void Suspension::ApplyTuningProfile(const Data::SuspensionTuningProfile& profile)
        {
            SettingsArray updatedSettings = m_settings;

            const auto applyAxle = [](SuspensionWheelSettings& wheel, const Data::SuspensionAxleTuning& tuning)
            {
                wheel.springStiffness              = tuning.springStiffness;
                wheel.strokeLength                 = tuning.strokeLength;
                wheel.compressionDamperCoefficient = tuning.compressionDamping;
                wheel.reboundDamperCoefficient     = tuning.reboundDamping;
                wheel.bumpStopStartRatio           = tuning.bumpStopStartRatio;
                wheel.bumpStopMaxForce             = tuning.bumpStopMaxForce;
                wheel.maxForce                     = tuning.maxForce;
            };

            // 車輪順は「前右、後右、前左、後左」。
            applyAxle(updatedSettings[0], profile.front);
            applyAxle(updatedSettings[2], profile.front);
            applyAxle(updatedSettings[1], profile.rear);
            applyAxle(updatedSettings[3], profile.rear);

            const AntiRollSettings antiRoll {
                profile.antiRoll.frontStiffness,
                profile.antiRoll.rearStiffness,
                profile.antiRoll.maxForce,
            };
            ApplySettings(updatedSettings, antiRoll);
        }

        /// <summary>
        /// ホイールのポーズをリセットする
        /// </summary>
        void Suspension::ResetWheelPoses()
        {
            if (!m_pTransform || !m_pRigidbody)
            {
                return;
            }
            const auto bodyRotation = System::Physics::ToPxQuat(m_pTransform->GetRotationQuaternion());
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const auto wheel = m_wheels[i];
                if (!wheel || !wheel->GetRigidbody() || !wheel->GetCollider())
                {
                    continue;
                }
                const auto offset   = m_settings[i].localAnchor - DSMath::Vector3::UnitY * m_settings[i].restLength;
                const auto position = m_pTransform->GetPosition()
                                      + DSMath::Vector3::Transform(offset, m_pTransform->GetRotationQuaternion());
                const auto rotation =
                    bodyRotation * physx::PxQuat((i == 0 || i == 2) ? m_steeringAngle : 0.0f, physx::PxVec3(0, 1, 0));
                wheel->GetRigidbody()->SetPose(position, System::Physics::ToQuaternion(rotation));
                wheel->GetRigidbody()->SetVelocity(m_pRigidbody->GetVelocityAtPosition(position));
                wheel->GetRigidbody()->SetAngularVelocity(m_pRigidbody->GetAngularVelocity());
                wheel->GetCollider()->ClearContacts();
                m_states[i]               = {};
                m_states[i].currentLength = m_settings[i].restLength;
            }
        }

        /// <summary>
        /// サスペンションが準備完了かどうかを返す
        /// </summary>
        /// <returns>準備完了かどうか</returns>
        bool Suspension::IsReady() const
        {
            return m_pRigidbody
                   && std::all_of(m_joints.begin(),
                                  m_joints.end(),
                                  [](const auto* joint)
                                  {
                                      return joint != nullptr;
                                  });
        }

        /// <summary>
        /// ジョイントを構成する内部関数
        /// </summary>
        void Suspension::ConfigureJoints()
        {
            if (!m_pRigidbody)
            {
                return;
            }
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const auto wheel = m_wheels[i];
                if (!wheel || !wheel->GetRigidbody() || !wheel->GetCollider() || wheel->GetRigidbody() == m_pRigidbody
                    || std::find(m_wheels.begin(), m_wheels.begin() + i, wheel) != m_wheels.begin() + i)
                {
                    continue;
                }
                const auto& settings = m_settings[i];
                const auto origin    = settings.localAnchor - DSMath::Vector3::UnitY * settings.restLength;
                const float yaw      = (i == 0 || i == 2) ? m_steeringAngle : 0.0f;
                const physx::PxTransform frame(System::Physics::ToPxVec3(origin),
                                               physx::PxQuat(yaw, physx::PxVec3(0, 1, 0)));
                auto*& joint = m_joints[i];
                if (!joint)
                {
                    auto physics    = API::Physics().GetPhysics();
                    auto bodyActor  = m_pRigidbody->GetActorHandle().GetActor();
                    auto wheelActor = wheel->GetRigidbody()->GetActorHandle().GetActor();
                    if (!physics || !bodyActor || !wheelActor || bodyActor == wheelActor || !frame.isValid())
                    {
                        continue;
                    }
                    // メインスレッドでStepの実行外に生成する。FinalizeでActorより先に解放する。
                    joint = physx::PxD6JointCreate(*physics,
                                                   bodyActor.get(),
                                                   frame,
                                                   wheelActor.get(),
                                                   physx::PxTransform(physx::PxIdentity));
                    if (!joint)
                    {
                        continue;
                    }
                    // 車軸Xの回転だけを自由にし、操舵方向と上下以外の移動は接続で保持する。
                    joint->setMotion(physx::PxD6Axis::eTWIST, physx::PxD6Motion::eFREE);
                    joint->setConstraintFlag(physx::PxConstraintFlag::eCOLLISION_ENABLED, false);
                    joint->setDrivePosition(physx::PxTransform(physx::PxIdentity), false);
                }
                joint->setLocalPose(physx::PxJointActorIndex::eACTOR0, frame);
                joint->setMotion(
                    physx::PxD6Axis::eY,
                    settings.strokeLength > 0.0f ? physx::PxD6Motion::eLIMITED : physx::PxD6Motion::eLOCKED);
                if (settings.strokeLength > 0.0f)
                {
                    physx::PxJointLinearLimitPair limit(physx::PxTolerancesScale(), 0.0f, settings.strokeLength);
                    limit.restitution = 0.0f;
                    joint->setLinearLimit(physx::PxD6Axis::eY, limit);
                }
                joint->setDrive(physx::PxD6Drive::eY,
                                physx::PxD6JointDrive(settings.springStiffness,
                                                      settings.compressionDamperCoefficient,
                                                      settings.maxForce,
                                                      false));
                joint->setConstraintFlag(physx::PxConstraintFlag::eDISABLE_CONSTRAINT, !IsActiveInHierarchy());
            }
        }

        /// <summary>
        /// サスペンションの状態を更新する内部関数
        /// </summary>
        void Suspension::UpdateStates()
        {
            if (!m_pTransform)
            {
                return;
            }
            const auto up = m_pTransform->GetUp();
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                auto& state          = m_states[i];
                const auto& settings = m_settings[i];
                state.grounded       = false;
                if (!m_joints[i] || !m_wheels[i] || !m_wheels[i]->IsActive())
                {
                    continue;
                }
                state.compression   = std::clamp(m_joints[i]->getRelativeTransform().p.y, 0.0f, settings.strokeLength);
                state.currentLength = settings.restLength - state.compression;
                state.compressionRatio =
                    settings.strokeLength > 0.0f ? state.compression / settings.strokeLength : 0.0f;
                if (const auto hit = m_wheels[i]->GetCollider()->FindSupportContact(up))
                {
                    state.grounded    = true;
                    state.hitPosition = hit->position;
                    state.hitNormal   = hit->normal;
                }
            }
        }

        /// <summary>
        /// 左右のサスペンション圧縮量の差から、車体の傾きを戻す力を加える内部関数
        /// </summary>
        /// <param name="leftWheelIndex">左車輪のインデックス</param>
        /// <param name="rightWheelIndex">右車輪のインデックス</param>
        /// <param name="stiffness">アンチロール剛性</param>
        /// <param name="up">車体の上方向ベクトル</param>
        void Suspension::ApplyAntiRollForce(std::size_t leftWheelIndex,
                                            std::size_t rightWheelIndex,
                                            float stiffness,
                                            const DSMath::Vector3& up)
        {
            if (!m_pRigidbody || leftWheelIndex >= WHEEL_COUNT || rightWheelIndex >= WHEEL_COUNT || stiffness <= 0.0f)
            {
                return;
            }

            SuspensionWheelState& leftState  = m_states[leftWheelIndex];
            SuspensionWheelState& rightState = m_states[rightWheelIndex];

            // 左右とも接地しているアクスルへアンチロールを適用する。
            if (!leftState.grounded || !rightState.grounded)
            {
                return;
            }

            // 左が多く縮んでいれば正、右が多く縮んでいれば負になる。
            const float strokeDifference = leftState.compression - rightState.compression;
            const float antiRollForce =
                std::clamp(stiffness * strokeDifference, -m_antiRollSettings.maxForce, m_antiRollSettings.maxForce);

            leftState.antiRollForce += antiRollForce;
            rightState.antiRollForce -= antiRollForce;
            leftState.totalForce  = leftState.suspensionForce + leftState.antiRollForce;
            rightState.totalForce = rightState.suspensionForce + rightState.antiRollForce;

            if (antiRollForce == 0.0f)
            {
                return;
            }

            // 左右へ等しい反対向きの力を加えることで、合計の上下力を増やさず、
            // 車体を水平へ戻すロール方向のトルクだけを発生させる。
            m_pRigidbody->AddForceAtLocalPosition(up * antiRollForce, m_settings[leftWheelIndex].localAnchor);
            m_pRigidbody->AddForceAtLocalPosition(-up * antiRollForce, m_settings[rightWheelIndex].localAnchor);
            m_wheels[leftWheelIndex]->GetRigidbody()->AddForce(-up * antiRollForce);
            m_wheels[rightWheelIndex]->GetRigidbody()->AddForce(up * antiRollForce);
        }

        /// <summary>
        /// 現在の操舵角を操舵対象のジョイントに反映する
        /// </summary>
        void Suspension::ApplySteeringAngle()
        {
            for (std::size_t i : {std::size_t(0), std::size_t(2)})
            {
                if (auto* joint = m_joints[i])
                {
                    auto frame = joint->getLocalPose(physx::PxJointActorIndex::eACTOR0);

                    frame.q = physx::PxQuat(m_steeringAngle, physx::PxVec3(0, 1, 0));

                    joint->setLocalPose(physx::PxJointActorIndex::eACTOR0, frame);
                }
            }
        }

        /// <summary>
        /// サスペンションのチューニング設定を生成する内部関数
        /// </summary>
        /// <returns>サスペンションのチューニング設定</returns>
        Data::SuspensionTuningProfile Suspension::BuildTuningProfile() const
        {
            Data::SuspensionTuningProfile profile;

            profile.front    = MakeAxleTuning(m_settings[0]);
            profile.rear     = MakeAxleTuning(m_settings[1]);
            profile.antiRoll = MakeAntiRollTuning(m_antiRollSettings);

            return profile;
        }

#ifdef _DEBUG
        /// <summary>
        /// 4輪の圧縮率と推定荷重をリングバッファへ記録する
        /// </summary>
        void Suspension::RecordTelemetry()
        {
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_compressionHistory[i][m_telemetryWriteIndex] = m_states[i].compressionRatio;
                m_forceHistory[i][m_telemetryWriteIndex]       = m_states[i].totalForce;
            }

            m_telemetryWriteIndex  = (m_telemetryWriteIndex + 1) % TELEMETRY_HISTORY_SIZE;
            m_telemetrySampleCount = (std::min)(m_telemetrySampleCount + 1, TELEMETRY_HISTORY_SIZE);
        }

        /// <summary>
        /// テレメトリ履歴を消去する
        /// </summary>
        void Suspension::ClearTelemetry()
        {
            for (auto& history : m_compressionHistory)
            {
                history.fill(0.0f);
            }
            for (auto& history : m_forceHistory)
            {
                history.fill(0.0f);
            }

            m_telemetryWriteIndex  = 0;
            m_telemetrySampleCount = 0;
        }

        /// <summary>
        /// 4輪テレメトリとリアルタイム調整用のImGuiウィンドウを描画する
        /// </summary>
        void Suspension::DrawDebugUI()
        {
            static constexpr std::array<const char*, WHEEL_COUNT> WHEEL_NAMES = {
                "Front Right",
                "Rear Right",
                "Front Left",
                "Rear Left",
            };

            ImGui::SetNextWindowSize(ImVec2(520.0f, 720.0f), ImGuiCond_FirstUseEver);
            if (!ImGui::Begin(m_debugFunctionName.c_str()))
            {
                ImGui::End();
                return;
            }

            ImGui::Text("Samples: %zu / %zu (60 Hz, %.1f sec)",
                        m_telemetrySampleCount,
                        TELEMETRY_HISTORY_SIZE,
                        static_cast<float>(m_telemetrySampleCount) / 60.0f);
            ImGui::Text("Grounded Wheels: %zu / %zu", GetGroundedWheelCount(), WHEEL_COUNT);
            ImGui::TextDisabled("Runtime values only. Reset restores startup settings.");
            ImGui::TextDisabled("Load estimates exclude stroke limit forces.");

            if (ImGui::CollapsingHeader("Current State", ImGuiTreeNodeFlags_DefaultOpen))
            {
                for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
                {
                    const SuspensionWheelState& wheelState = m_states[i];
                    ImGui::Text("%s: %s | Stroke %.1f%% | Load %.1f N",
                                WHEEL_NAMES[i],
                                wheelState.grounded ? "Grounded" : "Air",
                                wheelState.compressionRatio * 100.0f,
                                wheelState.totalForce);
                }
            }

            const int plotValueCount = static_cast<int>(m_telemetrySampleCount);
            const int plotOffset =
                m_telemetrySampleCount == TELEMETRY_HISTORY_SIZE ? static_cast<int>(m_telemetryWriteIndex) : 0;

            if (ImGui::CollapsingHeader("Stroke History", ImGuiTreeNodeFlags_DefaultOpen))
            {
                if (plotValueCount == 0)
                {
                    ImGui::TextDisabled("Waiting for physics samples...");
                }
                else
                {
                    for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
                    {
                        ImGui::PushID(static_cast<int>(i));
                        ImGui::Text("%s", WHEEL_NAMES[i]);
                        ImGui::PlotLines("##Stroke",
                                         m_compressionHistory[i].data(),
                                         plotValueCount,
                                         plotOffset,
                                         nullptr,
                                         0.0f,
                                         1.0f,
                                         ImVec2(0.0f, 60.0f));
                        ImGui::PopID();
                    }
                }
            }

            if (ImGui::CollapsingHeader("Load History", ImGuiTreeNodeFlags_DefaultOpen))
            {
                if (plotValueCount == 0)
                {
                    ImGui::TextDisabled("Waiting for physics samples...");
                }
                else
                {
                    float forceScaleMax = 1.0f;
                    for (const auto& wheelSettings : m_settings)
                    {
                        forceScaleMax = (std::max)(forceScaleMax, wheelSettings.maxForce + m_antiRollSettings.maxForce);
                    }

                    for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
                    {
                        ImGui::PushID(static_cast<int>(i));
                        ImGui::Text("%s", WHEEL_NAMES[i]);
                        ImGui::PlotLines("##Load",
                                         m_forceHistory[i].data(),
                                         plotValueCount,
                                         plotOffset,
                                         nullptr,
                                         -forceScaleMax,
                                         forceScaleMax,
                                         ImVec2(0.0f, 60.0f));
                        ImGui::PopID();
                    }
                }
            }

            if (ImGui::Button("Clear Graphs"))
            {
                ClearTelemetry();
            }

            ImGui::End();
        }
#endif
    }  // namespace Component
}  // namespace Game
