#include "SuspensionComponent.h"

#include "Rigidbody.h"
#include "Transform.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/game/object/GameObject.h"

#ifdef _DEBUG
    #include "engine/system/debug/DebugUI.h"
    #include "engine/utility/imgui/imgui.h"
#endif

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
                auto& wheel                        = m_settings[i];
                wheel.restLength                   = (std::max)(wheel.restLength, 0.0f);
                wheel.wheelRadius                  = (std::max)(wheel.wheelRadius, 0.0f);
                wheel.springStiffness              = (std::max)(wheel.springStiffness, 0.0f);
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

#ifdef _DEBUG
            // Resetボタンで復元できるよう、補正後の起動時設定を保存する。
            m_defaultSettings         = m_settings;
            m_defaultAntiRollSettings = m_antiRollSettings;
#endif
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

#ifdef _DEBUG
            // 複数の車が存在しても登録名が衝突しないよう、BehaviourのIDを使用する。
            m_debugFunctionName = "Suspension Debug##" + std::to_string(id());
            System::Debug::DebugUI::RegisterDebugFunction(m_debugFunctionName,
                                                          [this]()
                                                          {
                                                              DrawDebugUI();
                                                          });
#endif
        }

        /// <summary>
        /// デバッグUIの登録を解除する
        /// </summary>
        void SuspensionComponent::Finalize()
        {
#ifdef _DEBUG
            if (!m_debugFunctionName.empty())
            {
                System::Debug::DebugUI::UnregisterDebugFunction(m_debugFunctionName);
                m_debugFunctionName.clear();
            }
#endif
        }

        /// <summary>
        /// サスペンション設定一式を検証して反映する
        /// </summary>
        void SuspensionComponent::ApplySettings(const SettingsArray& settings, const AntiRollSettings& antiRollSettings)
        {
            m_settings         = settings;
            m_antiRollSettings = antiRollSettings;

            for (auto& wheel : m_settings)
            {
                wheel.restLength                   = (std::max)(wheel.restLength, 0.0f);
                wheel.wheelRadius                  = (std::max)(wheel.wheelRadius, 0.0f);
                wheel.springStiffness              = (std::max)(wheel.springStiffness, 0.0f);
                wheel.compressionDamperCoefficient = (std::max)(wheel.compressionDamperCoefficient, 0.0f);
                wheel.reboundDamperCoefficient     = (std::max)(wheel.reboundDamperCoefficient, 0.0f);
                wheel.bumpStopStartRatio           = std::clamp(wheel.bumpStopStartRatio, 0.0f, 0.999f);
                wheel.bumpStopMaxForce             = (std::max)(wheel.bumpStopMaxForce, 0.0f);
                wheel.maxForce                     = (std::max)(wheel.maxForce, 0.0f);
            }

            m_antiRollSettings.frontStiffness = (std::max)(m_antiRollSettings.frontStiffness, 0.0f);
            m_antiRollSettings.rearStiffness  = (std::max)(m_antiRollSettings.rearStiffness, 0.0f);
            m_antiRollSettings.maxForce       = (std::max)(m_antiRollSettings.maxForce, 0.0f);
        }

        /// <summary>
        /// プレイヤー調整項目を前後の各車輪へ反映する
        /// </summary>
        void SuspensionComponent::ApplyTuningProfile(const Data::SuspensionTuningProfile& profile)
        {
            SettingsArray updatedSettings = m_settings;

            const auto applyAxle = [](SuspensionWheelSettings& wheel, const Data::SuspensionAxleTuning& tuning)
            {
                wheel.springStiffness              = tuning.springStiffness;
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
        /// 現在適用されている設定を保存用プロフィールとして取得する
        /// </summary>
        Data::SuspensionTuningProfile SuspensionComponent::tuningProfile() const
        {
            Data::SuspensionTuningProfile profile;

            const auto readAxle = [](const SuspensionWheelSettings& wheel, Data::SuspensionAxleTuning& tuning)
            {
                tuning.springStiffness    = wheel.springStiffness;
                tuning.compressionDamping = wheel.compressionDamperCoefficient;
                tuning.reboundDamping     = wheel.reboundDamperCoefficient;
                tuning.bumpStopStartRatio = wheel.bumpStopStartRatio;
                tuning.bumpStopMaxForce   = wheel.bumpStopMaxForce;
                tuning.maxForce           = wheel.maxForce;
            };

            readAxle(m_settings[0], profile.front);
            readAxle(m_settings[1], profile.rear);
            profile.antiRoll.frontStiffness = m_antiRollSettings.frontStiffness;
            profile.antiRoll.rearStiffness  = m_antiRollSettings.rearStiffness;
            profile.antiRoll.maxForce       = m_antiRollSettings.maxForce;
            return profile;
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
            const DSMath::Vector3 bodyPosition    = m_pTransform->position();
            const DSMath::Quaternion bodyRotation = m_pTransform->rotationQuaternion();

            // 4輪それぞれを独立したサスペンションとして計算する。
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const SuspensionWheelSettings& settings = m_settings[i];
                SuspensionWheelState& state             = m_states[i];

                // この固定フレームのレイキャスト結果を書き込む前に、
                // 非接地かつサスペンションが自然長まで伸びた状態へリセットする。
                state.grounded         = false;
                state.currentLength    = settings.restLength;
                state.compression      = 0.0f;
                state.compressionRatio = 0.0f;
                state.springForce      = 0.0f;
                state.damperForce      = 0.0f;
                state.suspensionForce  = 0.0f;
                state.antiRollForce    = 0.0f;
                state.totalForce       = 0.0f;
                state.hitNormal        = up;

                // 車体ローカル座標で設定されたサスペンション取付位置を、車体の現在位置と回転を使ってワールド座標へ変換
                const DSMath::Vector3 anchorWorld =
                    bodyPosition + DSMath::Vector3::Transform(settings.localAnchor, bodyRotation);

                // レイは「サスペンション自然長 + タイヤ半径」だけ下方向へ飛ばす
                // ヒットしなかった場合に備え、仮のヒット位置をレイ終端へ設定
                const float rayLength = settings.restLength + settings.wheelRadius;
                state.hitPosition     = anchorWorld + down * rayLength;

                // 車自身のColliderへレイが当たらないよう、自分のPhysX剛体を除外対象として地面を検索
                const auto hit = API::Physics().Raycast(anchorWorld, down, rayLength, m_pRigidbody->pxRigidDynamic());
                if (!hit)
                {
                    // 地面がレイの範囲内にないため、この輪から支持力は発生させない
                    continue;
                }

                // 地面に当たった位置・法線を、この輪の接地状態として保存する
                state.grounded    = true;
                state.hitPosition = hit->position;
                state.hitNormal   = hit->normal;

                // レイ距離は取付位置から地面までの距離なので、タイヤ半径を引いて
                // 「取付位置からタイヤ中心まで」の現在のサスペンション長を求める
                // 0～自然長に制限し、負の長さや自然長以上の伸びを防ぐ
                state.currentLength = std::clamp(hit->distance - settings.wheelRadius, 0.0f, settings.restLength);

                // 圧縮量 x = 自然長 - 現在長
                // 自然長のときは0、地面に押し込まれるほど正の値が大きくなる
                state.compression = settings.restLength - state.currentLength;

                // 圧縮量を自然長で割り、0～1の圧縮率へ変換する
                // 自然長が0の場合は0除算を避けるため、圧縮率を0のままにする
                float compressionRatio = 0.0f;
                if (settings.restLength > 0.0001f)
                {
                    compressionRatio = std::clamp(state.compression / settings.restLength, 0.0f, 1.0f);
                }
                state.compressionRatio = compressionRatio;

                // 指定した圧縮率を超えた区間だけ、バンプストップの進行度を0～1で求める
                // 二乗することで、効き始めは滑らかで、完全圧縮へ近づくほど急激に硬くなる
                const float bumpStopRange = 1.0f - settings.bumpStopStartRatio;
                const float bumpStopProgress =
                    std::clamp((compressionRatio - settings.bumpStopStartRatio) / bumpStopRange, 0.0f, 1.0f);
                const float bumpStopForce = settings.bumpStopMaxForce * bumpStopProgress * bumpStopProgress;

                // 通常の線形ばね力 kx に、終端付近だけ働く非線形な
                // バンプストップ力を加えて、サスペンションの底突きを防ぐ
                const float springForce = settings.springStiffness * state.compression + bumpStopForce;
                state.springForce       = springForce;

                // 剛体の並進速度と回転速度を含めた、サスペンション取付位置の速度を取得
                // その速度をup方向へ射影し、サスペンション軸方向の速度だけを取り出す
                const DSMath::Vector3 pointVelocity = m_pRigidbody->velocityAtPosition(anchorWorld);
                const float velocityAlongUp         = pointVelocity.Dot(up);

                // up方向速度の符号を反転し、正なら縮み、負なら伸びを表す速度にする
                const float compressionVelocity = -velocityAlongUp;

                // 縮み時と伸び時で異なるダンパー係数を選ぶ
                // 縮み側を弱めて衝撃を吸収し、伸び側を強めて跳ね返りを抑える
                const float damperCoefficient = compressionVelocity >= 0.0f ? settings.compressionDamperCoefficient
                                                                            : settings.reboundDamperCoefficient;
                const float damperForce       = damperCoefficient * compressionVelocity;
                state.damperForce             = damperForce;

                // 非線形ばね力と非対称ダンパー力を合成して最終的な支持力を求める
                //   F = (kx + F_bump) + cv_compression
                // 下限を0にして地面を引っ張る力を防ぎ、上限で過大な力を抑える
                const float forceMagnitude = std::clamp(springForce + damperForce, 0.0f, settings.maxForce);
                state.suspensionForce      = forceMagnitude;
                state.totalForce           = forceMagnitude;

                if (forceMagnitude > 0.0f)
                {
                    // 計算した支持力を車体のup方向へ向け、重心ではなく、この輪のローカル取付位置へ加える
                    // 作用点が重心から離れているため、上下移動だけでなくロールやピッチも発生する
                    m_pRigidbody->AddForceAtLocalPosition(up * forceMagnitude, settings.localAnchor);
                }
            }

            // 4輪すべての接地状態と圧縮量が更新された後で、
            // 前後アクスルごとに左右ストローク差を使った復元力を加える。
            // 車輪順は「前右、後右、前左、後左」。
            ApplyAntiRollForce(2, 0, m_antiRollSettings.frontStiffness, up);
            ApplyAntiRollForce(3, 1, m_antiRollSettings.rearStiffness, up);

#ifdef _DEBUG
            // ImGuiの描画フレーム数ではなく、固定物理更新ごとに1サンプル記録する。
            RecordTelemetry();
#endif
        }

        /// <summary>
        /// 左右のサスペンション圧縮量の差から、車体の傾きを戻す力を加える
        /// </summary>
        void SuspensionComponent::ApplyAntiRollForce(std::size_t leftWheelIndex,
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

            // レイキャストタイヤには実体となるタイヤ質量がないため、
            // 片輪が浮いている場合は不自然な下向き力を発生させない。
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
        }

#ifdef _DEBUG
        /// <summary>
        /// 4輪の圧縮率と最終荷重をリングバッファへ記録する
        /// </summary>
        void SuspensionComponent::RecordTelemetry()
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
        void SuspensionComponent::ClearTelemetry()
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
        void SuspensionComponent::DrawDebugUI()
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
            ImGui::Text("Grounded Wheels: %zu / %zu", groundedWheelCount(), WHEEL_COUNT);
            ImGui::TextDisabled("Runtime values only. Reset restores startup settings.");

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
                                         -m_antiRollSettings.maxForce,
                                         forceScaleMax,
                                         ImVec2(0.0f, 60.0f));
                        ImGui::PopID();
                    }
                }
            }

            // 4輪へ同じ値を適用し、調整操作によって意図しない左右差が生まれるのを防ぐ。
            const auto applyToAllWheels = [this](float SuspensionWheelSettings::* member, float value)
            {
                for (auto& wheelSettings : m_settings)
                {
                    wheelSettings.*member = value;
                }
            };

            if (ImGui::CollapsingHeader("Spring / Damper", ImGuiTreeNodeFlags_DefaultOpen))
            {
                float springStiffness = m_settings[0].springStiffness;
                if (ImGui::SliderFloat("Spring Stiffness", &springStiffness, 100.0f, 5000.0f, "%.0f N/m"))
                {
                    applyToAllWheels(&SuspensionWheelSettings::springStiffness, springStiffness);
                }

                float compressionDamping = m_settings[0].compressionDamperCoefficient;
                if (ImGui::SliderFloat("Compression Damping", &compressionDamping, 0.0f, 1000.0f, "%.0f Ns/m"))
                {
                    applyToAllWheels(&SuspensionWheelSettings::compressionDamperCoefficient, compressionDamping);
                }

                float reboundDamping = m_settings[0].reboundDamperCoefficient;
                if (ImGui::SliderFloat("Rebound Damping", &reboundDamping, 0.0f, 1500.0f, "%.0f Ns/m"))
                {
                    applyToAllWheels(&SuspensionWheelSettings::reboundDamperCoefficient, reboundDamping);
                }
            }

            if (ImGui::CollapsingHeader("Bump Stop", ImGuiTreeNodeFlags_DefaultOpen))
            {
                float bumpStart = m_settings[0].bumpStopStartRatio;
                if (ImGui::SliderFloat("Start Ratio", &bumpStart, 0.5f, 0.95f, "%.2f"))
                {
                    applyToAllWheels(&SuspensionWheelSettings::bumpStopStartRatio, bumpStart);
                }

                float bumpForce = m_settings[0].bumpStopMaxForce;
                if (ImGui::SliderFloat("Bump Stop Force", &bumpForce, 0.0f, 10000.0f, "%.0f N"))
                {
                    applyToAllWheels(&SuspensionWheelSettings::bumpStopMaxForce, bumpForce);
                }

                float maximumForce = m_settings[0].maxForce;
                if (ImGui::SliderFloat("Wheel Max Force", &maximumForce, 100.0f, 20000.0f, "%.0f N"))
                {
                    applyToAllWheels(&SuspensionWheelSettings::maxForce, maximumForce);
                }
            }

            if (ImGui::CollapsingHeader("Anti-Roll", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::SliderFloat("Front Stiffness", &m_antiRollSettings.frontStiffness, 0.0f, 2000.0f, "%.0f N/m");
                ImGui::SliderFloat("Rear Stiffness", &m_antiRollSettings.rearStiffness, 0.0f, 2000.0f, "%.0f N/m");
                ImGui::SliderFloat("Anti-Roll Max Force", &m_antiRollSettings.maxForce, 0.0f, 5000.0f, "%.0f N");
            }

            if (ImGui::Button("Reset to Defaults"))
            {
                m_settings         = m_defaultSettings;
                m_antiRollSettings = m_defaultAntiRollSettings;
            }
            ImGui::SameLine();
            if (ImGui::Button("Clear Graphs"))
            {
                ClearTelemetry();
            }

            ImGui::End();
        }
#endif
    }  // namespace Component
}  // namespace Game
