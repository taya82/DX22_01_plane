//インクルード=================================================
#include "MainCamera.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "engine/game/component/PerspectiveCamera.h"
#include "engine/game/component/Transform.h"
#include "engine/game/data/CameraSettingsIO.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>

    #include "engine/system/ui/Renderer.h"
#endif

// API
#include "engine/api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float TELEPORT_DISTANCE = 20.0f;  // リスポーンとみなす1フレームの移動距離
            constexpr float RESET_FRAME_TIME  = 0.25f;  // 追従履歴を初期化する長いフレームの秒数

            /// <summary>
            /// 指数関数による補間率を計算する
            /// </summary>
            /// <param name="response">追従の応答係数（0以上。大きいほど素早く追従する）</param>
            /// <param name="dt">前フレームからの経過時間（秒、0以上）</param>
            /// <returns>経過時間に応じた0～1の補間率</returns>
            float FollowAlpha(float response, float dt)
            {
                // dtが増えても補間率が1を超えない指数補間。
                return 1.0f - std::exp(-response * dt);
            }

            /// <summary>
            /// 臨界減衰によって、値とその変化速度を滑らかに更新する
            /// </summary>
            /// <param name="target">追従先の目標値</param>
            /// <param name="response">追従の応答係数（正の値。大きいほど素早く追従する）</param>
            /// <param name="dt">前フレームからの経過時間（秒、0以上）</param>
            /// <param name="value">現在の値。更新後の値が格納される</param>
            /// <param name="velocity">現在の変化速度（値／秒）。更新後の速度が格納され、次回の計算に引き継ぐ</param>
            void SmoothFollow(float target, float response, float dt, float& value, float& velocity)
            {
                const float offset = value - target;
                const float step   = (velocity + response * offset) * dt;
                const float decay  = std::exp(-response * dt);
                value              = target + (offset + step) * decay;
                velocity           = (velocity - response * step) * decay;
            }

            /// <summary>
            /// 抑制開始距離を超えた分を滑らかに圧縮し、目標距離を最大距離へ徐々に近づける
            /// </summary>
            /// <param name="distance">補正前の目標水平距離</param>
            /// <returns>補正後の目標水平距離。抑制開始距離以下の場合は入力値をそのまま返す</returns>
            float SoftenFollowDistance(float distance, const Data::CameraSettings& settings)
            {
                if (distance <= settings.distanceSoftStart)
                {
                    return distance;
                }
                const float range = settings.maxDistance - settings.distanceSoftStart;
                return settings.distanceSoftStart + range * std::tanh((distance - settings.distanceSoftStart) / range);
            }

            /// <summary>
            /// ターゲットの後方へ規定距離、上方へ規定高さだけ離れたTPSカメラの位置を計算する
            /// </summary>
            /// <param name="targetPos">追従対象のワールド座標</param>
            /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
            /// <returns>TPSカメラの理想的なワールド座標</returns>
            DSMath::Vector3 CalculationTPSIdealPosition(const DSMath::Vector3& targetPos, float direction, const Data::CameraSettings& settings)
            {
                const auto forward = DSMath::Vector3(std::sin(direction), 0.0f, std::cos(direction));

                DSMath::Vector3 pos = targetPos;
                pos -= forward * settings.tpsDistance;
                pos.y += settings.tpsHeight;

                return pos;
            }
        }  // namespace

        /// <summary>
        /// レイヤーを設定とメンバ変数の初期化
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        MainCamera::MainCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_followDirection(0.0f),
            m_forwardSpeed(0.0f),
            m_lagFollowSpeed(0.0f),
            m_directionVelocity(0.0f),
            m_followDistance(m_settings.tpsDistance),
            m_distanceVelocity(0.0f),
            m_lookAhead(m_settings.lookAheadBase),
            m_lookAheadVelocity(0.0f),
            m_previousTargetDirection(0.0f),
            m_turnRate(0.0f),
            m_turnLookOffset(0.0f),
            m_turnLookVelocity(0.0f),
            m_followInitialized(false),
            m_followHeight(0.0f),
            m_verticalSpringHeight(0.0f),
            m_verticalSpringVelocity(0.0f)
        {}

        /// <summary>
        /// カメラコンポーネントの追加とデバックの登録
        /// </summary>
        void MainCamera::OnAwake()
        {
            GameObject::OnAwake();
            Data::CameraSettingsIO::Load(m_settings, m_settingsMessage);
            m_followInitialized = false;

#ifdef _DEBUG
            m_settingsBaseline = m_settings;
            m_uiPanelName      = "メインカメラ調整##MainCamera" + std::to_string(GetId());
            System::UI::RegisterPanel(m_uiPanelName,
                                      [this]()
                                      {
                                          DrawSettingsImGui();
                                      });
#endif

            m_camera = AddComponent<Component::PerspectiveCamera>();
            m_camera->RegisterTargetLayers({Core::Layer::DEFAULT, Core::Layer::WORLD_OBJECT});

            m_pTransform->SetPosition(DSMath::Vector3(0.0f, 20.0f, 0.0f));
        }

        /// <summary>
        /// カメラの破棄処理
        /// </summary>
        void MainCamera::OnDestroy()
        {
#ifdef _DEBUG
            if (!m_uiPanelName.empty())
            {
                System::UI::UnregisterPanel(m_uiPanelName);
            }
            m_uiPanelName.clear();
#endif
            GameObject::OnDestroy();
        }

        /// <summary>
        /// カメラの追従処理
        /// </summary>
        void MainCamera::LateUpdate()
        {
            const float dt = API::Timer().GetDeltaTime();
            if (m_camera && m_targetTransform && std::isfinite(dt) && dt > 0.0f)
            {
                UpdateFollowCamera(dt);
            }

            GameObject::LateUpdate();
        }

        /// <summary>
        /// 追従状態、カメラ位置、注視点を更新し、必要に応じて追従履歴を初期化する内部関数
        /// </summary>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowCamera(float dt)
        {
            const auto targetPos    = m_targetTransform->GetPosition();
            const float direction   = DirectX::XMConvertToRadians(m_targetTransform->GetRotation().y);
            const auto displacement = targetPos - m_previousTargetPosition;
            if (!m_followInitialized || dt > RESET_FRAME_TIME || displacement.LengthSquared() > TELEPORT_DISTANCE * TELEPORT_DISTANCE)
            {
                ResetFollowCamera(targetPos, direction);
            }
            else
            {
                UpdateFollowState(targetPos, direction, dt);
                UpdateCameraPosition(targetPos);
                UpdateLookAt(targetPos, dt);
            }

            m_previousTargetPosition = targetPos;
            m_camera->SetLookAt(m_smoothedLookAt);
        }

        /// <summary>
        /// 追従履歴を初期化し、カメラをターゲットの後方へ即座に配置する内部関数
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
        void MainCamera::ResetFollowCamera(const DSMath::Vector3& targetPos, float direction)
        {
            m_followDirection         = direction;
            m_forwardSpeed            = 0.0f;
            m_lagFollowSpeed          = 0.0f;
            m_directionVelocity       = 0.0f;
            m_followDistance          = m_settings.tpsDistance;
            m_distanceVelocity        = 0.0f;
            m_lookAhead               = m_settings.lookAheadBase;
            m_lookAheadVelocity       = 0.0f;
            m_previousTargetDirection = direction;
            m_turnRate                = 0.0f;
            m_turnLookOffset          = 0.0f;
            m_turnLookVelocity        = 0.0f;
            m_followHeight            = targetPos.y;
            m_verticalSpringHeight    = targetPos.y;
            m_verticalSpringVelocity  = 0.0f;
            const DSMath::Vector3 forward(std::sin(direction), 0.0f, std::cos(direction));
            m_smoothedLookAt = targetPos + forward * m_settings.lookAheadBase;
            m_smoothedLookAt.y += m_settings.tpsLookHeight;
            m_pTransform->SetPosition(CalculationTPSIdealPosition(targetPos, direction, m_settings));
            m_followInitialized = true;
        }

        /// <summary>
        /// 追従対象の前後方向の速度を推定し、回り込み角度、追従距離、高さを更新する内部関数
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowState(const DSMath::Vector3& targetPos, float direction, float dt)
        {
            const DSMath::Vector3 vehicleForward(std::sin(direction), 0.0f, std::cos(direction));
            const auto displacement  = targetPos - m_previousTargetPosition;
            const float forwardSpeed = displacement.Dot(vehicleForward) / dt;
            m_forwardSpeed += (forwardSpeed - m_forwardSpeed) * FollowAlpha(m_settings.speedResponse, dt);

            // ±180度をまたぐときも短い方向へ回り込む。
            const float directionDelta = std::atan2(std::sin(direction - m_followDirection), std::cos(direction - m_followDirection));
            SmoothFollow(m_followDirection + directionDelta, m_settings.followDirection, dt, m_followDirection, m_directionVelocity);
            m_followDirection = std::atan2(std::sin(m_followDirection), std::cos(m_followDirection));

            UpdateTurnLook(direction, dt);
            UpdateFollowDistance(dt);

            UpdateFollowHeight(targetPos.y, dt);
        }

        /// <summary>
        /// 車体の旋回角速度から、旋回側へ寄せる注視点の横ずれ量を滑らかに更新する内部関数
        /// </summary>
        /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateTurnLook(float direction, float dt)
        {
            // 角度の±180度の境界でも、差分は短い方向から求める。
            const float delta         = std::atan2(std::sin(direction - m_previousTargetDirection), std::cos(direction - m_previousTargetDirection));
            m_previousTargetDirection = direction;
            const float rawRate       = std::clamp(delta / dt, -m_settings.turnRateLimit, m_settings.turnRateLimit);
            m_turnRate += (rawRate - m_turnRate) * FollowAlpha(m_settings.turnRateResponse, dt);

            // デッドゾーンの境界で寄せ量が跳ねないよう、しきい値を差し引く。
            const float rateMagnitude = (std::max)(0.0f, std::abs(m_turnRate) - m_settings.turnRateDeadZone);
            const float signedRate    = m_turnRate >= 0.0f ? rateMagnitude : -rateMagnitude;
            const float speedRatio    = std::clamp(std::abs(m_forwardSpeed) / m_settings.turnLookFullSpeed, 0.0f, 1.0f);
            const float targetOffset  = m_settings.turnLookMax * std::tanh(signedRate / m_settings.turnRateForMax) * speedRatio;
            const float response = std::abs(targetOffset) < std::abs(m_turnLookOffset) ? m_settings.turnReturnResponse : m_settings.turnLookResponse;
            SmoothFollow(targetOffset, response, dt, m_turnLookOffset, m_turnLookVelocity);
        }

        /// <summary>
        /// 車の速度と加速時の追従の遅れに応じて、カメラの水平距離を滑らかに更新する内部関数
        /// </summary>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowDistance(float dt)
        {
            // 車の速度に少し遅れて追いつく速度を保持する。
            m_lagFollowSpeed += (m_forwardSpeed - m_lagFollowSpeed) * FollowAlpha(m_settings.lagSpeedResponse, dt);
            const float speedDifference = (std::max)(0.0f, m_forwardSpeed - m_lagFollowSpeed);
            const float forwardLag =
                m_settings.forwardLagMax > 0.0f
                    ? m_settings.forwardLagMax * std::tanh(speedDifference * m_settings.forwardLagTime / m_settings.forwardLagMax)
                    : 0.0f;

            // 加速時だけ距離が広がり、等速になると速度差が消えてカメラが追いつく。
            // 高速走行中のわずかな距離の増加は従来どおり残す。
            const float distanceExtra  = (std::min)(std::abs(m_forwardSpeed) * m_settings.distancePerSpeed, m_settings.distanceExtraMax);
            const float targetDistance = SoftenFollowDistance(m_settings.tpsDistance + distanceExtra + forwardLag, m_settings);
            SmoothFollow(targetDistance, m_settings.distanceResponse, dt, m_followDistance, m_distanceVelocity);
        }

        /// <summary>
        /// 減衰するばねで高さを追従し、行き過ぎて戻る上下の揺れを生成する内部関数
        /// </summary>
        /// <param name="targetHeight">追従対象のワールド座標の高さ</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowHeight(float targetHeight, float dt)
        {
            // 不足減衰の解析解。フレーム内では目標高さを一定として更新する。
            const float damping = m_settings.verticalDampingRatio * m_settings.verticalSpringResponse;
            const float frequency =
                m_settings.verticalSpringResponse * std::sqrt(1.0f - m_settings.verticalDampingRatio * m_settings.verticalDampingRatio);
            const float offset   = m_verticalSpringHeight - targetHeight;
            const float velocity = m_verticalSpringVelocity;
            const float decay    = std::exp(-damping * dt);
            const float cosine   = std::cos(frequency * dt);
            const float sine     = std::sin(frequency * dt);

            m_verticalSpringHeight = targetHeight + decay * (offset * cosine + (velocity + damping * offset) * sine / frequency);
            m_verticalSpringVelocity =
                decay
                * (velocity * cosine
                   - (damping * velocity + m_settings.verticalSpringResponse * m_settings.verticalSpringResponse * offset) * sine / frequency);

            // 車に対するばねのずれを増幅して、小さな上下動も強調する。
            // 増幅後に上限を適用し、出力はばねの内部状態へ戻さない。
            const float springOffset = m_verticalSpringHeight - targetHeight;
            m_followHeight =
                targetHeight + m_settings.maxVerticalOffset * std::tanh(springOffset * m_settings.verticalShakeGain / m_settings.maxVerticalOffset);
        }

        /// <summary>
        /// 更新済みの回り込み角度、追従距離、高さからカメラの位置を設定する内部関数
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        void MainCamera::UpdateCameraPosition(const DSMath::Vector3& targetPos)
        {
            const DSMath::Vector3 forward(std::sin(m_followDirection), 0.0f, std::cos(m_followDirection));
            auto pos = targetPos - forward * m_followDistance;
            pos.y    = m_followHeight + m_settings.tpsHeight;
            m_pTransform->SetPosition(pos);
        }

        /// <summary>
        /// 前方の先読み距離と旋回側への横ずれ量から注視点を計算する内部関数
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateLookAt(const DSMath::Vector3& targetPos, float dt)
        {
            const DSMath::Vector3 forward(std::sin(m_followDirection), 0.0f, std::cos(m_followDirection));
            const float targetLookAhead =
                std::clamp(m_settings.lookAheadBase + m_forwardSpeed * m_settings.lookAheadTime, 0.0f, m_settings.lookAheadMax);
            SmoothFollow(targetLookAhead, m_settings.lookResponse, dt, m_lookAhead, m_lookAheadVelocity);
            // 車と同じ移動基準を使い、旋回時に注視点だけが外側へ取り残されるのを防ぐ。
            const DSMath::Vector3 right(std::cos(m_followDirection), 0.0f, -std::sin(m_followDirection));
            // 右旋回は右を見ることで車を画面左へ、左旋回はその逆へ寄せる。
            m_smoothedLookAt = targetPos + forward * m_lookAhead + right * m_turnLookOffset;

            // 高さを別々に補間せず、上下動による視線の傾きの変化を抑える。
            m_smoothedLookAt.y = m_followHeight + m_settings.tpsLookHeight;
        }

#ifdef _DEBUG
        /// <summary>
        /// カメラの設定をImGuiで描画する
        /// </summary>
        void MainCamera::DrawSettingsImGui()
        {
            ImGui::SetNextWindowSize(ImVec2(720.0f, 740.0f), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSizeConstraints(ImVec2(560.0f, 480.0f), ImVec2(FLT_MAX, FLT_MAX));
            if (!ImGui::Begin(m_uiPanelName.c_str()))
            {
                ImGui::End();
                return;
            }

            const Data::CameraSettings defaults;
            const auto countChanges = [this]()
            {
                int count = 0;
                for (const auto& field : Data::CAMERA_SETTING_FIELDS)
                {
                    count += m_settings.*field.member != m_settingsBaseline.*field.member ? 1 : 0;
                }
                return count;
            };
            const auto help = [](const char* text)
            {
                if (ImGui::IsItemHovered())
                {
                    ImGui::BeginTooltip();
                    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
                    ImGui::TextUnformatted(text);
                    ImGui::PopTextWrapPos();
                    ImGui::EndTooltip();
                }
            };

            const int changeCount = countChanges();
            m_settingsDirty       = changeCount > 0;
            ImGui::TextColored(m_settingsDirty ? ImVec4(1.0f, 0.75f, 0.3f, 1.0f) : ImVec4(0.4f, 0.85f, 0.6f, 1.0f),
                               m_settingsDirty ? "未保存の変更：%d 項目" : "読込・保存時からの変更なし",
                               changeCount);
            ImGui::TextDisabled("変更は走行中のカメラに即時反映されます。");

            const char* groups[] = {"基本の構図", "追従", "上下の揺れ", "前方の先読み", "加速時の遅れ", "旋回時の注視点", "詳細設定", "すべての項目"};
            const char* descriptions[] = {"まず距離と高さを調整し、注視点の高さで画面内の車の位置を整えます。",
                                          "値を大きくすると素早く追従し、小さくするとゆっくり追いつきます。",
                                          "減衰比を小さくすると揺れが残ります。揺れの倍率を 0 にすると上下のずれを無効にできます。",
                                          "先読み距離を増やすと車の前方を見ます。時間係数を増やすと速度による変化が大きくなります。",
                                          "加速すると車から離れ、等速になると追いつきます。遅れ距離の上限を 0 にすると無効になります。",
                                          "旋回方向に注視点を寄せます。最大距離を 0 にすると無効、応答を上げると素早く動きます。",
                                          "速度推定や距離の制限を調整します。関連項目の上限は矛盾しないよう自動補正されます。",
                                          "用途ごとに全項目を表示します。黄色の項目は最後の読込・保存時から変更されています。"};
            ImGui::SetNextItemWidth(210.0f);
            ImGui::Combo("調整カテゴリ", &m_settingsGroup, groups, IM_ARRAYSIZE(groups));
            ImGui::TextWrapped("%s", descriptions[m_settingsGroup]);
            ImGui::Checkbox("微調整", &m_settingsFineAdjust);
            help("数値をドラッグする際の変化量を通常の 1/10 にします。係数などの小さな値は通常時も細かく調整できます。");
            ImGui::SameLine();
            ImGui::Checkbox("スライダー", &m_settingsUseSlider);
            help("許容範囲全体をスライダーで調整します。細かな調整には数値ドラッグを使ってください。");
            ImGui::SameLine();
            ImGui::Checkbox("変更した項目のみ", &m_settingsOnlyChanged);
            ImGui::TextDisabled("数値を左右にドラッグ / Ctrl + クリックで直接入力");
            ImGui::Separator();

            // 操作ボタンを画面下に残し、項目一覧だけをスクロールする。
            const float footerHeight = ImGui::GetFrameHeightWithSpacing() * 2.0f + ImGui::GetTextLineHeightWithSpacing() * 3.0f;
            bool changed             = false;
            int visibleCount         = 0;
            if (ImGui::BeginChild("##CameraSettingsFields", ImVec2(0.0f, -footerHeight), ImGuiChildFlags_Borders))
            {
                for (int group = 0; group < 7; ++group)
                {
                    if (m_settingsGroup != 7 && group != m_settingsGroup)
                    {
                        continue;
                    }

                    ImGui::PushID(group);
                    ImGui::TextUnformatted(groups[group]);
                    if (ImGui::BeginTable("##Fields", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp))
                    {
                        ImGui::TableSetupColumn("項目", ImGuiTableColumnFlags_WidthStretch, 1.1f);
                        ImGui::TableSetupColumn("調整値", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                        ImGui::TableSetupColumn("戻す", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                        ImGui::TableHeadersRow();

                        for (const auto& field : Data::CAMERA_SETTING_FIELDS)
                        {
                            float& value         = m_settings.*field.member;
                            const float baseline = m_settingsBaseline.*field.member;
                            if (std::string_view(field.group) != groups[group] || (m_settingsOnlyChanged && value == baseline))
                            {
                                continue;
                            }
                            ++visibleCount;
                            ImGui::PushID(field.key);
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            if (value != baseline)
                            {
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
                            }
                            ImGui::TextWrapped("%s", field.label);
                            if (value != baseline)
                            {
                                ImGui::PopStyleColor();
                            }
                            help("黄色は最後の読込・保存時から変更された項目です。右の『元の値』でその時点の値に戻せます。");

                            ImGui::TableSetColumnIndex(1);
                            ImGui::SetNextItemWidth(-1.0f);
                            const float step = (field.maximum <= 2.0f ? 0.001f : 0.01f) * (m_settingsFineAdjust ? 0.1f : 1.0f);
                            if (m_settingsUseSlider)
                            {
                                changed |= ImGui::SliderFloat("##Value", &value, field.minimum, field.maximum, "%.4f", ImGuiSliderFlags_AlwaysClamp);
                            }
                            else
                            {
                                changed |=
                                    ImGui::DragFloat("##Value", &value, step, field.minimum, field.maximum, "%.4f", ImGuiSliderFlags_AlwaysClamp);
                            }
                            ImGui::TextDisabled("初期値 %.3f / 元 %.3f", defaults.*field.member, baseline);
                            if (ImGui::IsItemHovered())
                            {
                                ImGui::SetTooltip("許容範囲：%.4f ～ %.4f", field.minimum, field.maximum);
                            }

                            ImGui::TableSetColumnIndex(2);
                            ImGui::BeginDisabled(value == baseline);
                            if (ImGui::SmallButton("元の値"))
                            {
                                value   = baseline;
                                changed = true;
                            }
                            ImGui::EndDisabled();
                            if (ImGui::SmallButton("初期値"))
                            {
                                value   = defaults.*field.member;
                                changed = true;
                            }
                            ImGui::PopID();
                        }
                        ImGui::EndTable();
                    }
                    ImGui::Spacing();
                    ImGui::PopID();
                }
                if (visibleCount == 0)
                {
                    ImGui::TextWrapped("このカテゴリには変更した項目がありません。");
                }
            }
            ImGui::EndChild();

            if (changed)
            {
                m_settings        = Data::CameraSettingsIO::Sanitize(m_settings);
                m_settingsMessage = "変更を反映しました。距離などの関連する上限値は必要に応じて補正されます。";
            }
            m_settingsDirty = countChanges() > 0;

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.42f, 0.55f, 1.0f));
            if (ImGui::Button("設定を保存", ImVec2(140.0f, 0.0f)))
            {
                if (Data::CameraSettingsIO::Save(m_settings, m_settingsMessage))
                {
                    m_settingsBaseline = m_settings;
                    m_settingsDirty    = false;
                }
            }
            ImGui::PopStyleColor();
            ImGui::SameLine();
            if (ImGui::Button("ファイルを再読込"))
            {
                ImGui::OpenPopup("設定の再読込");
            }
            ImGui::SameLine();
            if (ImGui::Button("すべて初期値に戻す"))
            {
                ImGui::OpenPopup("初期値へのリセット");
            }

            if (ImGui::BeginPopupModal("設定の再読込", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("現在の調整を破棄し、保存済みのファイルを読み込みますか？");
                if (ImGui::Button("読み込む"))
                {
                    if (Data::CameraSettingsIO::Load(m_settings, m_settingsMessage))
                    {
                        m_settingsBaseline  = m_settings;
                        m_settingsDirty     = false;
                        m_followInitialized = false;
                    }
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("キャンセル"))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            if (ImGui::BeginPopupModal("初期値へのリセット", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("すべての項目を初期値に戻しますか？ 保存するまでファイルは変わりません。");
                if (ImGui::Button("初期値に戻す"))
                {
                    m_settings          = defaults;
                    m_settingsDirty     = countChanges() > 0;
                    m_followInitialized = false;
                    m_settingsMessage   = "すべて初期値に戻しました。保存すると次回起動時にも反映されます。";
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("キャンセル"))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::TextWrapped("%s", m_settingsMessage.c_str());
            ImGui::TextDisabled("保存先：Assets/json/MainCameraSettings.json");
            ImGui::End();
        }
#endif
    }  // namespace Object
}  // namespace Game
