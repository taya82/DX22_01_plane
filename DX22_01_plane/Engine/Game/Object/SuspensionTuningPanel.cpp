//インクルード=================================================
#include "SuspensionTuningPanel.h"

#include <algorithm>
#include <cmath>
#include <external/ImGui/imgui.h>
#include <utility>

#include "Car.h"
#include "Engine/Game/Data/FreeRunPanelStyle.h"
#include "Engine/Game/Data/SuspensionSettingsIO.h"
#include "Engine/System/UI/Renderer.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

using System::Input::InputContext;

namespace Game
{
    namespace Object
    {
        namespace
        {
            /// <summary>
            /// 物理計算用の連続値を、プレイヤー向けの指定段階数へ変換する
            /// </summary>
            /// <param name="value">変換する物理計算用の値</param>
            /// <param name="minimum">物理計算用の最小値</param>
            /// <param name="maximum">物理計算用の最大値</param>
            /// <returns>変換された段階の調整値</returns>
            [[nodiscard]] int PhysicsValueToTuningLevel(float value, float minimum, float maximum, int maximumLevel = 5)
            {
                constexpr int MINIMUM_LEVEL = 1;
                const float ratio           = std::clamp((value - minimum) / (maximum - minimum), 0.0f, 1.0f);
                return MINIMUM_LEVEL + static_cast<int>(std::lround(ratio * static_cast<float>(maximumLevel - MINIMUM_LEVEL)));
            }

            /// <summary>
            /// プレイヤー向けの段階値を、物理計算用の連続値へ戻す
            /// </summary>
            /// <param name="level">変換する段階の調整値</param>
            /// <param name="minimum">物理計算用の最小値</param>
            /// <param name="maximum">物理計算用の最大値</param>
            /// <returns>変換された物理計算用の連続値</returns>
            [[nodiscard]] float TuningLevelToPhysicsValue(int level, float minimum, float maximum, int maximumLevel = 5)
            {
                constexpr int MINIMUM_LEVEL = 1;
                const int sanitizedLevel    = std::clamp(level, MINIMUM_LEVEL, maximumLevel);
                const float ratio           = static_cast<float>(sanitizedLevel - MINIMUM_LEVEL) / static_cast<float>(maximumLevel - MINIMUM_LEVEL);
                return minimum + (maximum - minimum) * ratio;
            }

            /// <summary>
            /// N/mで保持しているばね定数を、実車で使われるN/mmのスプリングレートとして操作する
            /// </summary>
            /// <param name="springStiffness">操作するばね定数</param>
            /// <returns>スライダーの操作結果</returns>
            bool DrawSpringRateSlider(float& springStiffness)
            {
                constexpr float NEWTONS_PER_METER_TO_NEWTONS_PER_MILLIMETER = 1.0f / 1000.0f;
                float springRate                                            = springStiffness * NEWTONS_PER_METER_TO_NEWTONS_PER_MILLIMETER;

                if (!ImGui::SliderFloat("##Value", &springRate, 0.1f, 5.0f, "%.1f N/mm"))
                {
                    return false;
                }

                springStiffness = springRate / NEWTONS_PER_METER_TO_NEWTONS_PER_MILLIMETER;
                return true;
            }

            /// <summary>
            /// 物理計算用のメートル値を、プレイヤー向けのmm単位で操作する
            /// </summary>
            /// <param name="strokeLength">操作するサスペンションストロークの長さ（メートル単位）</param>
            /// <returns>スライダーの操作結果</returns>
            bool DrawSuspensionStrokeSlider(float& strokeLength)
            {
                constexpr int MINIMUM_STROKE_MILLIMETERS = static_cast<int>(Game::Data::SuspensionAxleTuning::MIN_STROKE_LENGTH * 1000.0f);
                constexpr int MAXIMUM_STROKE_MILLIMETERS = static_cast<int>(Game::Data::SuspensionAxleTuning::MAX_STROKE_LENGTH * 1000.0f);

                int strokeMillimeters = static_cast<int>(std::lround(strokeLength * 1000.0f));

                if (!ImGui::SliderInt("##Value", &strokeMillimeters, MINIMUM_STROKE_MILLIMETERS, MAXIMUM_STROKE_MILLIMETERS, "%d mm"))
                {
                    return false;
                }

                strokeLength = static_cast<float>(strokeMillimeters) / 1000.0f;
                return true;
            }

            /// <summary>
            /// ダンパーやスタビライザーの内部値を、指定段階数の調整値として操作する
            /// </summary>
            /// <param name="physicsValue">操作する物理計算用の値</param>
            /// <param name="minimum">物理計算用の最小値</param>
            /// <param name="maximum">物理計算用の最大値</param>
            /// <returns>スライダーの操作結果</returns>
            bool DrawTuningLevelSlider(float& physicsValue, float minimum, float maximum, int maximumLevel = 5)
            {
                int level = PhysicsValueToTuningLevel(physicsValue, minimum, maximum, maximumLevel);

                if (!ImGui::SliderInt("##Value", &level, 1, maximumLevel, "%d / 5"))
                {
                    return false;
                }

                physicsValue = TuningLevelToPhysicsValue(level, minimum, maximum, maximumLevel);
                return true;
            }

            /// <summary>
            /// 1つの段階で縮み側・伸び側の減衰を連動させる。
            /// 既存プリセットの個別値は、プレイヤーが操作するまで保持する。
            /// </summary>
            bool DrawDamperStrengthSlider(Data::SuspensionAxleTuning& tuning)
            {
                int level = PhysicsValueToTuningLevel(tuning.compressionDamping, 0.0f, 1000.0f, 5);
                if (!ImGui::SliderInt("##Value", &level, 1, 5, "%d / 5"))
                {
                    return false;
                }

                tuning.compressionDamping = TuningLevelToPhysicsValue(level, 0.0f, 1000.0f, 5);
                tuning.reboundDamping     = TuningLevelToPhysicsValue(level, 0.0f, 1500.0f, 5);
                return true;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        SuspensionTuningPanel::SuspensionTuningPanel(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_selectedPresetIndex(0),
            m_hasUnsavedChanges(false),
            m_isDrawerOpen(false),
            m_focusDrawerOnNextFrame(false),
            m_drawerOpenAmount(0.0f),
            m_selectedHelpItem(TuningHelpItem::NONE),
            m_helpButtonCenterX(0.0f),
            m_helpButtonTopY(0.0f),
            m_tuningPanelScrollY(0.0f),
            m_selectedSection(TuningSection::FRONT)
        {}

        /// <summary>
        /// 保存済みプリセットを読み込み、Release共通のImGuiLayerへパネルを登録する
        /// </summary>
        void SuspensionTuningPanel::OnAwake()
        {
            GameObject::OnAwake();

            FreeRunPanelStyle::RegisterFont();

            // 保存済みの設定を復元し、通常のゲーム入力から開始する。
            LoadSettings();
            API::Input().SetGameplayInputBlocked(false);

            // 複数インスタンスが存在しても登録名が衝突しないようBehaviourのIDを使用する。
            m_uiFunctionName = "サスペンション調整##SuspensionTuning" + std::to_string(GetId());
            m_drawerTabName  = "##SuspensionDrawerTab" + std::to_string(GetId());

            System::UI::RegisterPanel(m_uiFunctionName,
                                      [this]()
                                      {
                                          DrawImGui();
                                      });
        }

        /// <summary>
        /// ImGuiLayerからパネルを解除して、参照とコンポーネントを破棄する
        /// </summary>
        void SuspensionTuningPanel::OnDestroy()
        {
            Deactivation();

            // シーン遷移中も入力禁止状態を残さない。
            API::Input().SetGameplayInputBlocked(false);

            if (!m_uiFunctionName.empty())
            {
                System::UI::UnregisterPanel(m_uiFunctionName);
                m_uiFunctionName.clear();
                m_drawerTabName.clear();
            }

            m_pCar.reset();
            GameObject::OnDestroy();
        }

        /// <summary>
        /// ドロワーの開閉状態とゲームプレイ入力の有効状態をまとめて切り替える
        /// </summary>
        void SuspensionTuningPanel::SetDrawerOpen(bool open)
        {
            if (m_isDrawerOpen == open)
            {
                return;
            }

            API::Audio().Play(open ? "UiOpenSE" : "UiBackSE");
            m_isDrawerOpen   = open;
            m_stickDirection = ImGuiKey_None;
            if (!open)
            {
                m_selectedHelpItem = TuningHelpItem::NONE;
            }

            API::Input().SetGameplayInputBlocked(open);
            if (open)
            {
                // コントローラーだけでもすぐ操作できるよう、表示時に選択項目へフォーカスする。
                m_focusDrawerOnNextFrame = true;
            }
        }

        /// <summary>
        /// 編集中のプロフィールを走行中の車へ即時反映する
        /// </summary>
        void SuspensionTuningPanel::ApplySettings()
        {
            m_tuningProfile = Data::SuspensionSettingsIO::Sanitize(m_tuningProfile);

            if (m_pCar)
            {
                m_pCar->ApplyTuningProfile(m_tuningProfile);
            }
        }

        /// <summary>
        /// JSONから全プリセットを読み込み、アクティブな設定を車へ反映する
        /// </summary>
        void SuspensionTuningPanel::LoadSettings()
        {
            const Data::SuspensionSettingsLoadResult result = Data::SuspensionSettingsIO::Load();
            m_presets                                       = result.collection;
            m_selectedPresetIndex                           = m_presets.activePresetIndex;
            m_tuningProfile                                 = m_presets.presets[m_selectedPresetIndex].profile;
            m_hasUnsavedChanges                             = !result.succeeded || result.migratedLegacyFormat;
            m_statusMessage                                 = result.message;

            ApplySettings();
        }

        /// <summary>
        /// UIで選択した保存済みプリセットを車へ適用し、アクティブ番号を保存する
        /// </summary>
        bool SuspensionTuningPanel::LoadSelectedPreset()
        {
            Data::SuspensionPresetSlot& slot = m_presets.presets[m_selectedPresetIndex];
            if (!slot.used)
            {
                m_statusMessage = "選択したプリセットは空です。";
                API::Audio().Play("UiErrorSE");
                return false;
            }

            // 選択スロットを車へ適用し、使用中の番号を更新する。
            m_tuningProfile             = slot.profile;
            m_presets.activePresetIndex = m_selectedPresetIndex;
            m_hasUnsavedChanges         = false;
            ApplySettings();

            // GameSceneが同じプリセットを選べるよう、読込時にもアクティブ番号を記録する。
            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(m_presets, Data::SuspensionSettingsIO::DEFAULT_FILE_PATH, &errorMessage))
            {
                m_statusMessage = "プリセットは適用しましたが、使用中スロットを保存できませんでした: " + errorMessage;
                API::Audio().Play("UiErrorSE");
                return false;
            }

            m_statusMessage = slot.name + "を読み込み、使用するプリセットとして選択しました。";
            API::Audio().Play("PresetSuccessSE");
            return true;
        }

        /// <summary>
        /// 現在車へ適用されている設定を、UIで選択したスロットへ保存する
        /// </summary>
        bool SuspensionTuningPanel::SaveSelectedPreset()
        {
            // 開発用テレメトリ等から値が変更された場合も、現在の車の値を保存対象にする。
            if (m_pCar)
            {
                m_tuningProfile = m_pCar->GetTuningProfile();
            }
            ApplySettings();

            Data::SuspensionPresetSlot& slot = m_presets.presets[m_selectedPresetIndex];
            // 現在の設定を選択スロットへコピーして保存形式を整える。
            slot.used                   = true;
            slot.profile                = m_tuningProfile;
            m_presets.activePresetIndex = m_selectedPresetIndex;
            m_presets                   = Data::SuspensionSettingsIO::Sanitize(m_presets);

            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(m_presets, Data::SuspensionSettingsIO::DEFAULT_FILE_PATH, &errorMessage))
            {
                m_statusMessage = errorMessage;
                API::Audio().Play("UiErrorSE");
                return false;
            }

            // 保存成功後に、編集状態を保存内容へ同期する。
            m_tuningProfile     = m_presets.presets[m_selectedPresetIndex].profile;
            m_hasUnsavedChanges = false;
            m_statusMessage     = m_presets.presets[m_selectedPresetIndex].name + "へ保存し、使用するプリセットとして選択しました。";
            API::Audio().Play("PresetSuccessSE");
            return true;
        }

        /// <summary>
        /// 選択された調整項目の説明だけを、説明ボタンの少し上に表示する
        /// </summary>
        void SuspensionTuningPanel::DrawTuningHelpPopup(float uiScale)
        {
            // 項目ごとの説明文。表示する項目は下の選択処理で決める。
            struct HelpContent
            {
                const char* description;
            };

            static constexpr HelpContent SPRING_STIFFNESS_HELP {
                "ばねの硬さを設定します。",
            };

            static constexpr HelpContent SUSPENSION_STROKE_HELP {
                "サスペンションが最大で縮める距離を設定します。",
            };

            static constexpr HelpContent DAMPER_STRENGTH_HELP {
                "揺れを抑えるダンパーの強さを1～5段階で設定します。",
            };

            static constexpr HelpContent BUMP_FORCE_HELP {
                "ストローク終端付近で働くバンプラバーの硬さを1～5段階で設定します。",
            };

            static constexpr HelpContent FRONT_ANTI_ROLL_HELP {
                "フロント側のスタビライザーの効きを1～5段階で設定します。",
            };

            static constexpr HelpContent REAR_ANTI_ROLL_HELP {
                "リア側のスタビライザーの効きを1～5段階で設定します。",
            };

            // 現在選択されている項目の説明を取得する。
            const HelpContent* help = nullptr;
            switch (m_selectedHelpItem)
            {
                case TuningHelpItem::SPRING_STIFFNESS:
                    help = &SPRING_STIFFNESS_HELP;
                    break;

                case TuningHelpItem::SUSPENSION_STROKE:
                    help = &SUSPENSION_STROKE_HELP;
                    break;

                case TuningHelpItem::DAMPER_STRENGTH:
                    help = &DAMPER_STRENGTH_HELP;
                    break;

                case TuningHelpItem::BUMP_STOP_MAX_FORCE:
                    help = &BUMP_FORCE_HELP;
                    break;

                case TuningHelpItem::FRONT_ANTI_ROLL_STIFFNESS:
                    help = &FRONT_ANTI_ROLL_HELP;
                    break;

                case TuningHelpItem::REAR_ANTI_ROLL_STIFFNESS:
                    help = &REAR_ANTI_ROLL_HELP;
                    break;

                case TuningHelpItem::NONE:
                    break;
            }

            if (!help)
            {
                return;
            }

            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            // 左右が画面外へはみ出さないよう、説明の幅と位置を補正する。
            const float popupMargin = 32.0f * uiScale;
            const float popupWidth  = std::max(1.0f, std::min(360.0f * uiScale, viewport->WorkSize.x - popupMargin));
            const float popupX =
                std::clamp(m_helpButtonCenterX - popupWidth * 0.5f,
                           viewport->WorkPos.x + popupMargin * 0.5f,
                           viewport->WorkPos.x + std::max(popupMargin * 0.5f, viewport->WorkSize.x - popupMargin * 0.5f - popupWidth));
            ImGui::SetNextWindowPos(ImVec2(popupX, m_helpButtonTopY - 8.0f * uiScale), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
            ImGui::SetNextWindowSize(ImVec2(popupWidth, 0.0f), ImGuiCond_Always);

            // ツールチップの描画レイヤーを使い、パネルを操作した後も説明を手前に表示する。
            // 入力を遮らないため、説明の表示中もスライダーを操作できる。
            if (ImGui::BeginTooltip())
            {
                ImGui::SetWindowFontScale(uiScale);
                ImGui::TextWrapped("%s", help->description);
                ImGui::EndTooltip();
            }
        }

        /// <summary>
        /// 左スティックの主方向を十字キーの1回分の操作に変換し、長押し中は繰り返す
        /// </summary>
        void SuspensionTuningPanel::UpdateStickNavigation()
        {
            if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_NoPopupHierarchy))
            {
                return;
            }

            constexpr float threshold = 0.5f;
            const auto stick          = API::Input().IsLeftAnalogStick(InputContext::UI);
            ImGuiKey direction        = ImGuiKey_None;
            if (std::abs(stick.x) >= threshold && std::abs(stick.x) >= std::abs(stick.y))
            {
                direction = stick.x < 0.0f ? ImGuiKey_GamepadDpadLeft : ImGuiKey_GamepadDpadRight;
            }
            else if (std::abs(stick.y) >= threshold)
            {
                direction = stick.y < 0.0f ? ImGuiKey_GamepadDpadDown : ImGuiKey_GamepadDpadUp;
            }

            const bool changed = direction != m_stickDirection;
            m_stickDirection   = direction;
            const double now   = ImGui::GetTime();
            if (direction == ImGuiKey_None || (!changed && now < m_nextStickRepeat))
            {
                return;
            }

            // 項目移動も編集中のスライダーも、既存の十字キー操作と同じ経路で処理する。
            auto& io          = ImGui::GetIO();
            m_nextStickRepeat = now + (changed ? io.KeyRepeatDelay : io.KeyRepeatRate);
            if (!ImGui::IsKeyDown(direction))
            {
                io.AddKeyEvent(direction, true);
                io.AddKeyEvent(direction, false);
            }
        }

        /// <summary>
        /// サスペンション調整・プリセット保存用のImGuiウィンドウを描画する
        /// </summary>
        void SuspensionTuningPanel::DrawImGui()
        {
            if (!IsExistence() || !IsActive() || !m_pCar || API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            // --- 入力処理：確認ダイアログを優先し、説明とドロワーを閉じる ---
            const bool hasOpenPopup = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
            const bool hadHelp      = m_selectedHelpItem != TuningHelpItem::NONE;
            const bool backPressed  = API::Input().IsButtonTrigger(XINPUT_B, InputContext::UI);
            const bool closeHelp    = backPressed || API::Input().IsKeyTrigger(VK_ESCAPE, InputContext::UI);
            if (!hasOpenPopup && hadHelp && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || closeHelp))
            {
                m_selectedHelpItem = TuningHelpItem::NONE;
                if (closeHelp)
                {
                    API::Audio().Play("UiBackSE");
                }
            }

            // View／Backボタンは、タブにフォーカスがなくても開閉に使える。
            if (!hasOpenPopup && API::Input().IsButtonTrigger(XINPUT_BACK, InputContext::UI))
            {
                SetDrawerOpen(!m_isDrawerOpen);
            }

            if (!hasOpenPopup && !hadHelp && m_isDrawerOpen && backPressed)
            {
                SetDrawerOpen(false);
            }

            // --- レイアウト：画面倍率と開閉アニメーション ---
            constexpr float ANIMATION_SPEED = 5.0f;

            ImGuiViewport* viewport      = ImGui::GetMainViewport();
            const float uiScale          = FreeRunPanelStyle::CalculateScale(*viewport);
            const float drawerBaseWidth  = 520.0f * uiScale;
            const float drawerBaseHeight = 760.0f * uiScale;
            const float tabWidth         = 64.0f * uiScale;
            const float tabHeight        = 144.0f * uiScale;

            // フレーム時間に応じて開閉量を更新する。
            const float targetOpenAmount = m_isDrawerOpen ? 1.0f : 0.0f;
            const float animationStep    = ImGui::GetIO().DeltaTime * ANIMATION_SPEED;
            if (m_drawerOpenAmount < targetOpenAmount)
            {
                m_drawerOpenAmount = std::min(targetOpenAmount, m_drawerOpenAmount + animationStep);
            }
            else if (m_drawerOpenAmount > targetOpenAmount)
            {
                m_drawerOpenAmount = std::max(targetOpenAmount, m_drawerOpenAmount - animationStep);
            }

            // 開閉の始端と終端を滑らかにするSmoothstep補間。
            const float slideRatio   = m_drawerOpenAmount * m_drawerOpenAmount * (3.0f - 2.0f * m_drawerOpenAmount);
            const float drawerWidth  = std::max(1.0f, std::min(drawerBaseWidth, viewport->WorkSize.x - tabWidth));
            const float drawerHeight = std::max(1.0f, std::min(drawerBaseHeight, viewport->WorkSize.y));
            const float rightEdge    = viewport->WorkPos.x + viewport->WorkSize.x;
            const float drawerX      = rightEdge - drawerWidth * slideRatio;
            const float drawerY      = viewport->WorkPos.y + (viewport->WorkSize.y - drawerHeight) * 0.5f;
            const float tabY         = viewport->WorkPos.y + (viewport->WorkSize.y - tabHeight) * 0.5f;

            FreeRunPanelStyle::PushStyle(uiScale);

            // パネルと一緒に動く開閉タブ。閉じている間も画面右端にこの部分だけが残る。
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos(ImVec2(drawerX - tabWidth, tabY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(tabWidth, tabHeight), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

            // タブはボタン側だけに枠を描き、異なる角丸の枠が重なるのを防ぐ。
            const float tabBorderThickness = ImGui::GetStyle().WindowBorderSize;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            constexpr ImGuiWindowFlags tabFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize
                                                  | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;
            if (ImGui::Begin(m_drawerTabName.c_str(), nullptr, tabFlags))
            {
                ImGui::SetWindowFontScale(uiScale);

                // チャコールのカードにオレンジのラインを添え、ゲームメニューらしい開閉タブにする。
                // VIEWの行は空白で残し、開閉で矢印とラベルの縦位置が変わらないようにする。
                const char* tabLabel = m_isDrawerOpen ? "＞\n\n閉じる\n\n " : "＜\n\n調整\n\nVIEW";
                const ImVec2 tabMin  = ImGui::GetCursorScreenPos();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.21f, 0.23f, 0.98f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.34f, 0.30f, 0.27f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.84f, 0.34f, 0.05f, 1.00f));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, tabBorderThickness);
                if (ImGui::Button(tabLabel, ImVec2(tabWidth, tabHeight)))
                {
                    SetDrawerOpen(!m_isDrawerOpen);
                }
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(3);

                // 左端の細いラインを常に見せ、閉じているときも調整メニューの位置を伝える。
                ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(tabMin.x + 5.0f * uiScale, tabMin.y + 16.0f * uiScale),
                                                          ImVec2(tabMin.x + 9.0f * uiScale, tabMin.y + tabHeight - 16.0f * uiScale),
                                                          IM_COL32(242, 111, 25, 255),
                                                          2.0f * uiScale);
            }
            ImGui::End();
            ImGui::PopStyleVar(2);

            // 完全に格納された後は、画面外の本体ウィンドウを生成しない。
            if (m_drawerOpenAmount <= 0.0f)
            {
                FreeRunPanelStyle::PopStyle();
                return;
            }

            ImGui::SetNextWindowViewport(viewport->ID);
            // ドロワー本体は開閉タブと同じアニメーション位置に配置する。
            ImGui::SetNextWindowPos(ImVec2(drawerX, drawerY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(drawerWidth, drawerHeight), ImGuiCond_Always);

            const bool focusDrawerThisFrame = std::exchange(m_focusDrawerOnNextFrame, false);
            if (focusDrawerThisFrame)
            {
                ImGui::SetNextWindowFocus();
            }

            constexpr ImGuiWindowFlags drawerFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize
                                                     | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
                                                     | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;
            if (!ImGui::Begin(m_uiFunctionName.c_str(), nullptr, drawerFlags))
            {
                ImGui::End();
                FreeRunPanelStyle::PopStyle();
                return;
            }
            ImGui::SetWindowFontScale(uiScale);

            // 独自ヘッダー。標準タイトルバーを使わず、ゲーム内メニューとして見せる。
            ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f), "サスペンション設定");
            ImGui::SameLine();
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 96.0f * uiScale);
            if (ImGui::Button("閉じる", ImVec2(78.0f * uiScale, 0.0f)))
            {
                SetDrawerOpen(false);
            }
            ImGui::TextDisabled("走行しながらサスペンションの変化を確認できます");
            ImGui::Separator();

            // 保存状態と直前の操作結果。
            if (m_hasUnsavedChanges)
            {
                ImGui::TextColored(ImVec4(1.00f, 0.68f, 0.18f, 1.00f), "● 未保存の変更あり");
            }
            else
            {
                ImGui::TextColored(ImVec4(0.30f, 0.92f, 0.52f, 1.00f), "● 保存済み");
            }

            if (!m_statusMessage.empty())
            {
                ImGui::TextWrapped("%s", m_statusMessage.c_str());
            }

            ImGui::Spacing();

            // --- プリセット選択：使用中のスロットと操作対象を表示 ---
            ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f), "プリセット");
            const float presetSpacing = ImGui::GetStyle().ItemSpacing.x;
            const float presetWidth   = (ImGui::GetContentRegionAvail().x - presetSpacing * 2.0f) / 3.0f;
            for (std::size_t index = 0; index < m_presets.presets.size(); ++index)
            {
                const Data::SuspensionPresetSlot& slot = m_presets.presets[index];
                const bool selected                    = index == m_selectedPresetIndex;
                const bool active                      = index == m_presets.activePresetIndex;
                const std::string cardLabel            = slot.used && active ? slot.name + "\n使用中" : slot.name;

                ImGui::PushID(static_cast<int>(index));
                if (selected)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.94f, 0.49f, 0.12f, 1.00f));
                }
                else if (active)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.50f, 0.39f, 0.30f, 1.00f));
                }
                else if (!slot.used)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.31f, 0.32f, 0.34f, 1.00f));
                }
                else
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.40f, 0.41f, 0.43f, 1.00f));
                }

                ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
                if (ImGui::Button(cardLabel.c_str(), ImVec2(presetWidth, 54.0f * uiScale)) && !selected)
                {
                    // 選択だけでは設定を変更せず、保存先または読込元を切り替える。
                    m_selectedPresetIndex = index;
                    API::Audio().Play("UiMoveSE");
                }
                ImGui::PopStyleVar();
                ImGui::PopStyleColor();
                if (focusDrawerThisFrame && index == m_selectedPresetIndex)
                {
                    ImGui::SetItemDefaultFocus();
                }
                ImGui::PopID();

                if (index + 1 < m_presets.presets.size())
                {
                    ImGui::SameLine();
                }
            }

            ImGui::Spacing();

            // --- 調整対象：フロント・リア・スタビライザーの切り替え ---
            const float sectionSpacing   = ImGui::GetStyle().ItemSpacing.x;
            const float sectionWidth     = (ImGui::GetContentRegionAvail().x - sectionSpacing * 2.0f) / 3.0f;
            const auto drawSectionButton = [this, sectionWidth, uiScale](const char* label, TuningSection section)
            {
                const bool selected = m_selectedSection == section;
                if (selected)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.94f, 0.49f, 0.12f, 1.00f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.00f, 1.00f, 1.00f, 1.00f));
                }

                if (ImGui::Button(label, ImVec2(sectionWidth, 38.0f * uiScale)))
                {
                    if (!selected)
                    {
                        API::Audio().Play("UiMoveSE");
                    }
                    m_selectedSection  = section;
                    m_selectedHelpItem = TuningHelpItem::NONE;
                }

                if (selected)
                {
                    ImGui::PopStyleColor(2);
                }
            };

            drawSectionButton("フロント", TuningSection::FRONT);
            ImGui::SameLine();
            drawSectionButton("リア", TuningSection::REAR);
            ImGui::SameLine();
            drawSectionButton("スタビライザー", TuningSection::ANTI_ROLL);

            // --- 調整行：項目名・スライダー・説明ボタンを共通描画 ---
            bool changed = false;
            const auto drawTuningRow =
                [this, &changed, uiScale](const char* label, auto&& drawValue, const char* lowLabel, const char* highLabel, TuningHelpItem helpItem)
            {
                ImGui::TableNextRow(ImGuiTableRowFlags_None, 54.0f * uiScale);
                ImGui::PushID(label);

                // 左列：調整項目名。
                ImGui::TableSetColumnIndex(0);
                ImGui::AlignTextToFramePadding();
                ImGui::TextWrapped("%s", label);

                // 中央列：値の編集と、低い値・高い値の意味を表示。
                ImGui::TableSetColumnIndex(1);
                // 上下移動で斜めの列が選ばれないよう、説明ボタンと操作領域の高さを揃える。
                const float controlHeight  = 36.0f * uiScale;
                const float sliderPaddingY = std::max(0.0f, (controlHeight - ImGui::GetFontSize()) * 0.5f);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, sliderPaddingY));
                ImGui::SetNextItemWidth(-1.0f);
                const bool valueChanged = drawValue();
                ImGui::PopStyleVar();
                changed |= valueChanged;
                if (valueChanged || ImGui::IsItemActive())
                {
                    m_selectedHelpItem = TuningHelpItem::NONE;
                }

                const float scaleStartX = ImGui::GetCursorPosX();
                const float scaleWidth  = ImGui::GetContentRegionAvail().x;
                ImGui::TextDisabled("%s", lowLabel);
                ImGui::SameLine();
                ImGui::SetCursorPosX(scaleStartX + scaleWidth - ImGui::CalcTextSize(highLabel).x);
                ImGui::TextDisabled("%s", highLabel);

                // 右列：円形の説明ボタン。
                ImGui::TableSetColumnIndex(2);
                const float diameter   = controlHeight;
                const ImVec2 buttonMin = ImGui::GetCursorScreenPos();

                // 通常のButtonの操作・ナビゲーションを保ち、背景だけを円で描画する。
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, diameter * 0.5f);
                const bool helpPressed = ImGui::Button("##Help", ImVec2(diameter, diameter));
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(3);

                const ImVec2 center(buttonMin.x + diameter * 0.5f, buttonMin.y + diameter * 0.5f);
                const ImGuiCol buttonColor = ImGui::IsItemActive()    ? ImGuiCol_ButtonActive
                                             : ImGui::IsItemHovered() ? ImGuiCol_ButtonHovered
                                                                      : ImGuiCol_Button;
                ImDrawList* drawList       = ImGui::GetWindowDrawList();
                drawList->AddCircleFilled(center, diameter * 0.5f, ImGui::GetColorU32(buttonColor));

                // 行の余白ではなく、点を含む「i」の字面を円の中心に合わせる。
                ImFontBaked* fontBaked   = ImGui::GetFontBaked();
                const ImFontGlyph* glyph = fontBaked->FindGlyph('i');
                const float glyphScale   = ImGui::GetFontSize() / fontBaked->Size;
                const ImVec2 textPosition(center.x - (glyph->X0 + glyph->X1) * 0.5f * glyphScale,
                                          center.y - (glyph->Y0 + glyph->Y1) * 0.5f * glyphScale);
                drawList->AddText(textPosition, ImGui::GetColorU32(ImGuiCol_Text), "i");

                if (helpPressed)
                {
                    m_selectedHelpItem = helpItem;
                    API::Audio().Play("UiConfirmSE");
                }

                if (m_selectedHelpItem == helpItem)
                {
                    m_helpButtonCenterX = center.x;
                    m_helpButtonTopY    = buttonMin.y;
                }
                ImGui::PopID();
            };

            // 項目名と説明ボタンの幅を固定し、残りをスライダーに割り当てる。
            const auto beginTuningTable = [uiScale]()
            {
                const bool began = ImGui::BeginTable("##TuningTable", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp);
                if (began)
                {
                    ImGui::TableSetupColumn("項目", ImGuiTableColumnFlags_WidthFixed, 150.0f * uiScale);
                    ImGui::TableSetupColumn("調整", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("情報", ImGuiTableColumnFlags_WidthFixed, 64.0f * uiScale);
                }

                return began;
            };

            // --- 項目一覧：選択中の調整対象をスクロール領域に表示 ---
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f * uiScale);
            // 親の切替・保存ボタンと選択範囲を共有し、十字キーで一覧の外へも移動できるようにする。
            const bool tuningChildVisible = ImGui::BeginChild("##TuningPanel",
                                                              ImVec2(0.0f, -142.0f * uiScale),
                                                              ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened,
                                                              ImGuiWindowFlags_None);

            // スクロールバー・ホイール・ナビゲーションによる一覧の移動時は説明を閉じる。
            const float tuningPanelScrollY = ImGui::GetScrollY();
            if (tuningPanelScrollY != m_tuningPanelScrollY)
            {
                m_selectedHelpItem = TuningHelpItem::NONE;
            }
            m_tuningPanelScrollY = tuningPanelScrollY;

            // 左スティックの標準操作に加え、右スティックでも一覧全体をスクロールする。
            if (tuningChildVisible && m_isDrawerOpen && !hasOpenPopup && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
            {
                const float scrollDirection =
                    (ImGui::IsKeyDown(ImGuiKey_GamepadRStickDown) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(ImGuiKey_GamepadRStickUp) ? 1.0f : 0.0f);
                constexpr float SCROLL_SPEED = 420.0f;
                if (scrollDirection != 0.0f)
                {
                    const float scrollY = std::clamp(tuningPanelScrollY + scrollDirection * SCROLL_SPEED * uiScale * ImGui::GetIO().DeltaTime,
                                                     0.0f,
                                                     ImGui::GetScrollMaxY());
                    if (scrollY != tuningPanelScrollY)
                    {
                        ImGui::SetScrollY(scrollY);
                        m_selectedHelpItem = TuningHelpItem::NONE;
                    }
                }
            }

            if (tuningChildVisible)
            {
                // BeginChildは独立したImGuiウィンドウになるため、親と同じ文字倍率を明示的に設定する。
                ImGui::SetWindowFontScale(uiScale);

                switch (m_selectedSection)
                {
                    case TuningSection::FRONT:
                    case TuningSection::REAR:
                    {
                        const bool front                   = m_selectedSection == TuningSection::FRONT;
                        Data::SuspensionAxleTuning& tuning = front ? m_tuningProfile.front : m_tuningProfile.rear;
                        ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f), front ? "フロントサスペンション" : "リアサスペンション");
                        ImGui::TextDisabled("値は現在の車へリアルタイムで反映されます");
                        ImGui::Separator();
                        ImGui::PushID(front ? "Front" : "Rear");
                        if (beginTuningTable())
                        {
                            drawTuningRow(
                                "ばねの硬さ",
                                [&tuning]()
                                {
                                    return DrawSpringRateSlider(tuning.springStiffness);
                                },
                                "ソフト",
                                "ハード",
                                TuningHelpItem::SPRING_STIFFNESS);

                            drawTuningRow(
                                "ストローク",
                                [&tuning]()
                                {
                                    return DrawSuspensionStrokeSlider(tuning.strokeLength);
                                },
                                "短い",
                                "長い",
                                TuningHelpItem::SUSPENSION_STROKE);

                            drawTuningRow(
                                "ダンパーの強さ",
                                [&tuning]()
                                {
                                    return DrawDamperStrengthSlider(tuning);
                                },
                                "弱い",
                                "強い",
                                TuningHelpItem::DAMPER_STRENGTH);

                            drawTuningRow(
                                "バンプラバーの硬さ",
                                [&tuning]()
                                {
                                    return DrawTuningLevelSlider(tuning.bumpStopMaxForce, 0.0f, 10000.0f, 5);
                                },
                                "ソフト",
                                "ハード",
                                TuningHelpItem::BUMP_STOP_MAX_FORCE);

                            ImGui::EndTable();
                        }
                        ImGui::PopID();
                        break;
                    }

                    case TuningSection::ANTI_ROLL:
                        ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f), "スタビライザー");
                        ImGui::TextDisabled("前を強くするとアンダー寄り、後ろを強くするとオーバー寄り");
                        ImGui::Separator();
                        ImGui::PushID("AntiRoll");
                        if (beginTuningTable())
                        {
                            drawTuningRow(
                                "フロントスタビライザー",
                                [this]()
                                {
                                    return DrawTuningLevelSlider(m_tuningProfile.antiRoll.frontStiffness, 0.0f, 2000.0f, 5);
                                },
                                "弱い",
                                "強い",
                                TuningHelpItem::FRONT_ANTI_ROLL_STIFFNESS);

                            drawTuningRow(
                                "リアスタビライザー",
                                [this]()
                                {
                                    return DrawTuningLevelSlider(m_tuningProfile.antiRoll.rearStiffness, 0.0f, 2000.0f, 5);
                                },
                                "弱い",
                                "強い",
                                TuningHelpItem::REAR_ANTI_ROLL_STIFFNESS);

                            ImGui::EndTable();
                        }
                        ImGui::PopID();
                        break;
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            // 操作で変更があったフレームだけ、車へ反映して未保存状態にする。
            if (changed)
            {
                ApplySettings();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "変更した設定を現在の車へ反映しました。";

                // ドラッグ中も設定は毎回反映し、ダイヤル音だけ間隔を空ける。
                constexpr double TICK_INTERVAL = 0.13;
                const double now               = ImGui::GetTime();
                if (now >= m_nextTickTime)
                {
                    API::Audio().Play("UiTickSE");
                    m_nextTickTime = now + TICK_INTERVAL;
                }
            }

            ImGui::Separator();

            // --- 設定操作：初期化・保存・読込 ---
            const float actionSpacing = ImGui::GetStyle().ItemSpacing.x;
            const float actionWidth   = (ImGui::GetContentRegionAvail().x - actionSpacing * 2.0f) / 3.0f;

            // 長いラベルに合わせて余白を確保し、3ボタンの文字サイズを揃える。
            const float presetActionTextWidth =
                std::max(ImGui::CalcTextSize("選択中プリセットへ保存").x, ImGui::CalcTextSize("選択中プリセットを読込").x);
            const float presetActionTextScale = std::min(0.875f, std::max(1.0f, actionWidth - 20.0f * uiScale) / presetActionTextWidth);
            ImGui::PushFont(System::UI::GetFont(FreeRunPanelStyle::FONT_NAME), 16.0f * presetActionTextScale);
            if (ImGui::Button("初期設定に戻す", ImVec2(actionWidth, 36.0f * uiScale)))
            {
                m_tuningProfile     = Data::SuspensionSettingsIO::GetDefaultProfile();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "初期設定を適用しました。保存するとプリセットへ反映されます。";
                ApplySettings();
                API::Audio().Play("UiConfirmSE");
            }
            ImGui::SameLine();
            if (ImGui::Button("選択中プリセットへ保存", ImVec2(actionWidth, 36.0f * uiScale)))
            {
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("プリセットの上書き##SuspensionTuningPanel");
                    API::Audio().Play("UiOpenSE");
                }
                else
                {
                    (void)SaveSelectedPreset();
                }
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(!m_presets.presets[m_selectedPresetIndex].used);
            if (ImGui::Button("選択中プリセットを読込", ImVec2(actionWidth, 36.0f * uiScale)))
            {
                if (m_hasUnsavedChanges)
                {
                    ImGui::OpenPopup("未保存設定の破棄##SuspensionTuningPanel");
                    API::Audio().Play("UiOpenSE");
                }
                else
                {
                    (void)LoadSelectedPreset();
                }
            }
            ImGui::EndDisabled();
            ImGui::PopFont();

            ImGui::TextDisabled("View：開閉   左スティック／十字キー：移動・調整   A：決定   B：戻る");
            if (m_isDrawerOpen && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
            {
                UpdateStickNavigation();
            }

            // 上書きと破棄の確認で、キャンセル操作と選択移動の音を共通にする。
            const auto drawCancelButton = [this, uiScale, backPressed]()
            {
                ImGui::SameLine();
                const bool cancelled     = ImGui::Button("キャンセル", ImVec2(120.0f * uiScale, 0.0f)) || backPressed;
                const bool cancelFocused = ImGui::IsItemFocused();
                if (cancelled)
                {
                    API::Audio().Play("UiBackSE");
                    ImGui::CloseCurrentPopup();
                }
                else if (!ImGui::IsWindowAppearing() && m_cancelFocused != cancelFocused)
                {
                    API::Audio().Play("UiMoveSE");
                }
                m_cancelFocused = cancelFocused;
            };

            // --- 確認ダイアログ：既存プリセットへの上書き ---
            FreeRunPanelStyle::SetNextPopupCentered();
            if (ImGui::BeginPopupModal(
                    "プリセットの上書き##SuspensionTuningPanel",
                    nullptr,
                    ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
            {
                ImGui::SetWindowFontScale(uiScale);
                ImGui::Text("現在の設定で%sを上書きしますか？", m_presets.presets[m_selectedPresetIndex].name.c_str());

                // ボタン2個と間隔をひとまとまりとして、内容領域の中央に配置する。
                const float buttonRowWidth = 240.0f * uiScale + ImGui::GetStyle().ItemSpacing.x;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (ImGui::GetContentRegionAvail().x - buttonRowWidth) * 0.5f));
                if (ImGui::Button("上書きする", ImVec2(120.0f * uiScale, 0.0f)))
                {
                    (void)SaveSelectedPreset();
                    ImGui::CloseCurrentPopup();
                }
                drawCancelButton();
                UpdateStickNavigation();
                ImGui::EndPopup();
            }

            // --- 確認ダイアログ：読込前の未保存変更の破棄 ---
            FreeRunPanelStyle::SetNextPopupCentered();
            if (ImGui::BeginPopupModal(
                    "未保存設定の破棄##SuspensionTuningPanel",
                    nullptr,
                    ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
            {
                ImGui::SetWindowFontScale(uiScale);
                ImGui::Text("未保存の変更を破棄して%sを読み込みますか？", m_presets.presets[m_selectedPresetIndex].name.c_str());

                // 幅の異なるボタンも、間隔を含めた全体の幅で中央に揃える。
                const float buttonRowWidth = 260.0f * uiScale + ImGui::GetStyle().ItemSpacing.x;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (ImGui::GetContentRegionAvail().x - buttonRowWidth) * 0.5f));
                if (ImGui::Button("破棄して読み込む", ImVec2(140.0f * uiScale, 0.0f)))
                {
                    (void)LoadSelectedPreset();
                    ImGui::CloseCurrentPopup();
                }
                drawCancelButton();
                UpdateStickNavigation();
                ImGui::EndPopup();
            }

            // 行の描画で更新されたボタン位置を使って説明を表示する。
            DrawTuningHelpPopup(uiScale);

            ImGui::End();
            FreeRunPanelStyle::PopStyle();
        }
    }  // namespace Object
}  // namespace Game
