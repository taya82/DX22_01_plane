//インクルード=================================================
#include "SuspensionUI.h"

#include <algorithm>
#include <cmath>
#include <external/ImGui/imgui.h>
#include <utility>

#include "Car.h"
#include "engine/game/data/SuspensionSettingsIO.h"
#include "engine/system/ui/ImGuiLayer.h"

// API
#include "engine/api/InputManagerAPI.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr int SUSPENSION_STYLE_COLOR_COUNT = 25;
            constexpr int SUSPENSION_STYLE_VAR_COUNT   = 11;

            /// <summary>
            /// SuspensionUIだけに適用するゲーム用の配色と余白を設定する
            /// </summary>
            /// <param name="uiScale">UIのスケール</param>
            void PushSuspensionUiStyle(float uiScale)
            {
                ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.24f, 0.25f, 0.27f, 0.98f));
                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.30f, 0.31f, 0.33f, 0.98f));
                ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.27f, 0.28f, 0.30f, 0.99f));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.62f, 0.42f, 0.25f, 0.90f));
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.94f, 0.94f, 0.95f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImVec4(0.66f, 0.67f, 0.70f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.37f, 0.38f, 0.40f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.96f, 0.59f, 0.25f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.91f, 0.40f, 0.08f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.35f, 0.36f, 0.38f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.51f, 0.43f, 0.36f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.65f, 0.45f, 0.29f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.95f, 0.48f, 0.10f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(1.00f, 0.66f, 0.24f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.53f, 0.41f, 0.31f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.96f, 0.58f, 0.22f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.91f, 0.40f, 0.08f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(1.00f, 0.43f, 0.05f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.48f, 0.49f, 0.51f, 0.90f));
                ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.27f, 0.28f, 0.30f, 0.78f));
                ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.33f, 0.34f, 0.36f, 0.78f));
                ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.05f, 0.05f, 0.06f, 0.72f));
                ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(0.70f, 0.27f, 0.04f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0.92f, 0.41f, 0.07f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, ImVec4(0.56f, 0.23f, 0.06f, 1.00f));

                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * uiScale, 16.0f * uiScale));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f * uiScale, 7.0f * uiScale));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(9.0f * uiScale, 8.0f * uiScale));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(7.0f * uiScale, 5.0f * uiScale));
                ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 12.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 8.0f * uiScale);
            }

            /// <summary>
            /// SuspensionUIだけに適用するゲーム用の配色と余白を解除する
            /// </summary>
            void PopSuspensionUiStyle()
            {
                ImGui::PopStyleVar(SUSPENSION_STYLE_VAR_COUNT);
                ImGui::PopStyleColor(SUSPENSION_STYLE_COLOR_COUNT);
            }

            /// <summary>
            /// 次に描画するポップアップをメインウィンドウの中央へ固定する
            /// </summary>
            void SetNextSuspensionPopupCentered()
            {
                const ImGuiViewport* viewport = ImGui::GetMainViewport();
                const ImVec2 center(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f,
                                    viewport->WorkPos.y + viewport->WorkSize.y * 0.5f);
                ImGui::SetNextWindowViewport(viewport->ID);
                ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            }

            /// <summary>
            ///  ゲームの標準解像度1280x720を基準に、現在のウィンドウへ収まるUI倍率を求める
            /// </summary>
            /// <param name="viewport">対象のビューポート</param>
            /// <returns>計算されたUIスケール</returns>
            [[nodiscard]] float CalculateSuspensionUiScale(const ImGuiViewport& viewport)
            {
                constexpr float REFERENCE_WIDTH  = 1280.0f;
                constexpr float REFERENCE_HEIGHT = 720.0f;
                constexpr float MINIMUM_SCALE    = 0.65f;
                constexpr float MAXIMUM_SCALE    = 2.00f;

                const float widthScale  = viewport.WorkSize.x / REFERENCE_WIDTH;
                const float heightScale = viewport.WorkSize.y / REFERENCE_HEIGHT;
                return std::clamp(std::min(widthScale, heightScale), MINIMUM_SCALE, MAXIMUM_SCALE);
            }

            /// <summary>
            /// 物理計算用の連続値を、プレイヤー向けの1～20段階へ変換する
            /// </summary>
            /// <param name="value">変換する物理計算用の値</param>
            /// <param name="minimum">物理計算用の最小値</param>
            /// <param name="maximum">物理計算用の最大値</param>
            /// <returns>変換された1～20段階の調整値</returns>
            [[nodiscard]] int PhysicsValueToTuningLevel(float value, float minimum, float maximum)
            {
                constexpr int MINIMUM_LEVEL = 1;
                constexpr int MAXIMUM_LEVEL = 20;
                const float ratio           = std::clamp((value - minimum) / (maximum - minimum), 0.0f, 1.0f);
                return MINIMUM_LEVEL
                       + static_cast<int>(std::lround(ratio * static_cast<float>(MAXIMUM_LEVEL - MINIMUM_LEVEL)));
            }

            /// <summary>
            /// プレイヤー向けの1～20段階を、物理計算用の連続値へ戻す
            /// </summary>
            /// <param name="level">変換する1～20段階の調整値</param>
            /// <param name="minimum">物理計算用の最小値</param>
            /// <param name="maximum">物理計算用の最大値</param>
            /// <returns>変換された物理計算用の連続値</returns>
            [[nodiscard]] float TuningLevelToPhysicsValue(int level, float minimum, float maximum)
            {
                constexpr int MINIMUM_LEVEL = 1;
                constexpr int MAXIMUM_LEVEL = 20;
                const int sanitizedLevel    = std::clamp(level, MINIMUM_LEVEL, MAXIMUM_LEVEL);
                const float ratio           = static_cast<float>(sanitizedLevel - MINIMUM_LEVEL)
                                    / static_cast<float>(MAXIMUM_LEVEL - MINIMUM_LEVEL);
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
                float springRate = springStiffness * NEWTONS_PER_METER_TO_NEWTONS_PER_MILLIMETER;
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
                constexpr int MINIMUM_STROKE_MILLIMETERS =
                    static_cast<int>(Game::Data::SuspensionAxleTuning::MIN_STROKE_LENGTH * 1000.0f);
                constexpr int MAXIMUM_STROKE_MILLIMETERS =
                    static_cast<int>(Game::Data::SuspensionAxleTuning::MAX_STROKE_LENGTH * 1000.0f);

                int strokeMillimeters = static_cast<int>(std::lround(strokeLength * 1000.0f));
                if (!ImGui::SliderInt("##Value",
                                      &strokeMillimeters,
                                      MINIMUM_STROKE_MILLIMETERS,
                                      MAXIMUM_STROKE_MILLIMETERS,
                                      "%d mm"))
                {
                    return false;
                }

                strokeLength = static_cast<float>(strokeMillimeters) / 1000.0f;
                return true;
            }

            /// <summary>
            /// ダンパーやスタビライザーの内部値を、1～20段階の調整値として操作する
            /// </summary>
            /// <param name="physicsValue">操作する物理計算用の値</param>
            /// <param name="minimum">物理計算用の最小値</param>
            /// <param name="maximum">物理計算用の最大値</param>
            /// <returns>スライダーの操作結果</returns>
            bool DrawTuningLevelSlider(float& physicsValue, float minimum, float maximum)
            {
                int level = PhysicsValueToTuningLevel(physicsValue, minimum, maximum);
                if (!ImGui::SliderInt("##Value", &level, 1, 20, "%d / 20"))
                {
                    return false;
                }

                physicsValue = TuningLevelToPhysicsValue(level, minimum, maximum);
                return true;
            }

            /// <summary>
            /// 物理計算用の作動開始率を、実車の調整項目に近いクリアランス表示で操作する
            /// </summary>
            /// <param name="startRatio">操作する物理計算用の作動開始率</param>
            /// <param name="strokeLength">操作するサスペンションストロークの長さ（メートル単位）</param>
            /// <returns>スライダーの操作結果</returns>
            bool DrawBumpStopClearanceSlider(float& startRatio, float strokeLength)
            {
                constexpr float MINIMUM_START_RATIO = 0.50f;
                constexpr float MAXIMUM_START_RATIO = 0.95f;

                const float strokeMillimeters = (std::max)(strokeLength * 1000.0f, 1.0f);
                const int minimumClearance    = static_cast<int>(std::lround(strokeMillimeters * MINIMUM_START_RATIO));
                const int maximumClearance    = static_cast<int>(std::lround(strokeMillimeters * MAXIMUM_START_RATIO));
                int clearance                 = static_cast<int>(std::lround(strokeMillimeters * startRatio));
                clearance                     = std::clamp(clearance, minimumClearance, maximumClearance);

                if (!ImGui::SliderInt("##Value", &clearance, minimumClearance, maximumClearance, "%d mm"))
                {
                    return false;
                }

                startRatio = std::clamp(static_cast<float>(clearance) / strokeMillimeters,
                                        MINIMUM_START_RATIO,
                                        MAXIMUM_START_RATIO);
                return true;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// /// <param name="scene">所属しているシーン</param>
        /// <param name="car">4輪の調整値を受け取る車への参照</param>
        SuspensionUI::SuspensionUI(Core::Layer layer,
                                   my::observer_ptr<Scene::GameScene> scene,
                                   my::observer_ptr<Car> car) :
            GameObject(layer, scene),
            m_pCar(car),
            m_selectedPresetIndex(0),
            m_hasUnsavedChanges(false),
            m_returnToTitleRequest(false),
            m_returnToTitleAfterOverwrite(false),
            m_isDrawerOpen(false),
            m_focusDrawerOnNextFrame(false),
            m_drawerOpenAmount(0.0f),
            m_selectedHelpItem(TuningHelpItem::NONE),
            m_selectedSection(TuningSection::FRONT)
        {}

        SuspensionUI::~SuspensionUI() = default;

        /// <summary>
        /// 保存済みプリセットを車へ適用し、Release共通のImGuiLayerへパネルを登録する
        /// </summary>
        void SuspensionUI::Initialize()
        {
            GameObject::Initialize();
            LoadSettings();
            API::Input().SetGameplayInputBlocked(false);

            // 複数インスタンスが存在しても登録名が衝突しないようBehaviourのIDを使用する。
            m_uiFunctionName = "サスペンション調整##SuspensionTuning" + std::to_string(GetId());
            m_drawerTabName  = "##SuspensionDrawerTab" + std::to_string(GetId());
            System::UI::ImGuiLayer::RegisterPanel(m_uiFunctionName,
                                                  [this]()
                                                  {
                                                      DrawImGui();
                                                  });
        }

        /// <summary>
        /// ImGuiLayerからパネルを解除して、参照とコンポーネントを破棄する
        /// </summary>
        void SuspensionUI::Finalize()
        {
            // シーン遷移中も入力禁止状態を残さない。
            API::Input().SetGameplayInputBlocked(false);

            if (!m_uiFunctionName.empty())
            {
                System::UI::ImGuiLayer::UnregisterPanel(m_uiFunctionName);
                m_uiFunctionName.clear();
                m_drawerTabName.clear();
            }

            m_pCar.reset();
            GameObject::Finalize();
        }

        /// <summary>
        /// ドロワーの開閉状態とゲームプレイ入力の有効状態をまとめて切り替える
        /// </summary>
        void SuspensionUI::SetDrawerOpen(bool open)
        {
            m_isDrawerOpen = open;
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
        void SuspensionUI::ApplySettings()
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
        void SuspensionUI::LoadSettings()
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
        bool SuspensionUI::LoadSelectedPreset()
        {
            Data::SuspensionPresetSlot& slot = m_presets.presets[m_selectedPresetIndex];
            if (!slot.used)
            {
                m_statusMessage = "選択したプリセットは空です。";
                return false;
            }

            m_tuningProfile             = slot.profile;
            m_presets.activePresetIndex = m_selectedPresetIndex;
            m_hasUnsavedChanges         = false;
            ApplySettings();

            // GameSceneが同じプリセットを選べるよう、読込時にもアクティブ番号を記録する。
            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(m_presets,
                                                  Data::SuspensionSettingsIO::DEFAULT_FILE_PATH,
                                                  &errorMessage))
            {
                m_statusMessage = "プリセットは適用しましたが、使用中スロットを保存できませんでした: " + errorMessage;
                return false;
            }

            m_statusMessage = slot.name + "を読み込み、使用するプリセットとして選択しました。";
            return true;
        }

        /// <summary>
        /// 現在車へ適用されている設定を、UIで選択したスロットへ保存する
        /// </summary>
        bool SuspensionUI::SaveSelectedPreset()
        {
            // 開発用テレメトリ等から値が変更された場合も、現在の車の値を保存対象にする。
            if (m_pCar)
            {
                m_tuningProfile = m_pCar->GetTuningProfile();
            }
            ApplySettings();

            Data::SuspensionPresetSlot& slot = m_presets.presets[m_selectedPresetIndex];
            slot.used                        = true;
            slot.profile                     = m_tuningProfile;
            m_presets.activePresetIndex      = m_selectedPresetIndex;
            m_presets                        = Data::SuspensionSettingsIO::Sanitize(m_presets);

            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(m_presets,
                                                  Data::SuspensionSettingsIO::DEFAULT_FILE_PATH,
                                                  &errorMessage))
            {
                m_statusMessage = errorMessage;
                return false;
            }

            m_tuningProfile     = m_presets.presets[m_selectedPresetIndex].profile;
            m_hasUnsavedChanges = false;
            m_statusMessage =
                m_presets.presets[m_selectedPresetIndex].name + "へ保存し、使用するプリセットとして選択しました。";
            return true;
        }

        /// <summary>
        /// 選択された調整項目の役割と、数値を変えたときの影響を表示する
        /// </summary>
        void SuspensionUI::DrawTuningHelpPopup(float uiScale)
        {
            struct HelpContent
            {
                const char* title;
                const char* description;
                const char* lowerEffect;
                const char* higherEffect;
                const char* caution;
            };

            static constexpr HelpContent SPRING_STIFFNESS_HELP {
                "スプリングレート",
                "スプリングの硬さをN/mmで設定します。内部ではサスペンションを押し戻す力へ変換されます。",
                "路面の凹凸を吸収しやすくなりますが、加減速や旋回時に車体が大きく傾きやすくなります。",
                "車体の姿勢変化が小さくなり、操作への反応が速くなりますが、路面で跳ねやすくなります。",
                "高すぎるとタイヤが路面へ追従できず、グリップが落ちる場合があります。",
            };
            static constexpr HelpContent SUSPENSION_STROKE_HELP {
                "サスペンションストローク",
                "サスペンションが最大で縮める距離です。車高やレイの到達距離とは分離して調整できます。",
                "姿勢変化が小さく反応が速くなりますが、段差や着地で底突きしやすくなります。",
                "大きな衝撃を吸収しやすくなりますが、加減速や旋回時の車体移動が大きくなります。",
                "変更するとバンプストップクリアランスの調整範囲もストロークに合わせて変化します。",
            };
            static constexpr HelpContent COMPRESSION_DAMPING_HELP {
                "コンプレッション",
                "サスペンションが縮む速さへの抵抗を1～20段階で設定します。着地時などに影響します。",
                "素早く縮むため乗り越えは柔らかくなりますが、底突きや急な姿勢変化が起きやすくなります。",
                "沈み込みをゆっくりにして姿勢を保ちますが、衝撃が車体へ伝わりやすくなります。",
                "高すぎるとタイヤが段差を吸収できず、接地が不安定になる場合があります。",
            };
            static constexpr HelpContent REBOUND_DAMPING_HELP {
                "リバウンド",
                "縮んだサスペンションが戻る速さへの抵抗を1～20段階で設定します。揺れの収まり方に影響します。",
                "素早く伸びるためタイヤは路面へ戻りやすい一方、車体が何度も上下へ揺れやすくなります。",
                "揺れがゆっくり収まり姿勢が安定しますが、連続した段差では縮んだ状態が残りやすくなります。",
                "高すぎるとサスペンションが戻り切らず、走るほど車高が下がる場合があります。",
            };
            static constexpr HelpContent BUMP_START_HELP {
                "バンプストップクリアランス",
                "バンプラバーへ接触するまでの余裕をmmで設定します。作動を始めるタイミングに影響します。",
                "早い段階からバンプラバーが働くため底突きしにくくなりますが、柔らかく使えるストロークが減ります。",
                "通常のスプリングを長く使えるため滑らかに動きますが、強い着地で底突きしやすくなります。",
                "小さいほど早く、大きいほど遅く作動します。極端な設定では乗り心地や安定性が悪化します。",
            };
            static constexpr HelpContent BUMP_FORCE_HELP {
                "バンプラバーの硬さ",
                "ストローク終端付近で働くバンプラバーの硬さを1～20段階で設定します。",
                "終端付近も柔らかくなりますが、大きな落下や段差で底まで縮み切りやすくなります。",
                "強い衝撃でも底突きしにくくなりますが、終端で急に押し返される感覚が強くなります。",
                "開始位置と組み合わせて調整します。開始が遅く最大力が高いと、急激な反発になりやすいです。",
            };
            static constexpr HelpContent FRONT_ANTI_ROLL_HELP {
                "フロントスタビライザー",
                "フロント側のスタビライザーの効きを1～20段階で設定し、旋回時の車体の傾きを抑えます。",
                "フロントが独立して動きやすくなり接地性は上がりますが、車体の傾きが大きくなります。",
                "ハンドルへの反応と姿勢が安定しますが、高すぎるとフロントのグリップが先に失われやすくなります。",
                "強くしすぎると曲がりにくいアンダーステア傾向になります。",
            };
            static constexpr HelpContent REAR_ANTI_ROLL_HELP {
                "リアスタビライザー",
                "リア側のスタビライザーの効きを1～20段階で設定し、旋回時のリア側の傾きを抑えます。",
                "リアが路面へ追従しやすく安定方向になりますが、旋回反応は穏やかになります。",
                "車が旋回方向へ向きやすくなりますが、高すぎるとリアが滑りやすくなります。",
                "強くしすぎるとオーバーステアやスピンが起きやすくなります。",
            };
            const HelpContent* help = nullptr;
            switch (m_selectedHelpItem)
            {
                case TuningHelpItem::SPRING_STIFFNESS:
                    help = &SPRING_STIFFNESS_HELP;
                    break;
                case TuningHelpItem::SUSPENSION_STROKE:
                    help = &SUSPENSION_STROKE_HELP;
                    break;
                case TuningHelpItem::COMPRESSION_DAMPING:
                    help = &COMPRESSION_DAMPING_HELP;
                    break;
                case TuningHelpItem::REBOUND_DAMPING:
                    help = &REBOUND_DAMPING_HELP;
                    break;
                case TuningHelpItem::BUMP_STOP_START_RATIO:
                    help = &BUMP_START_HELP;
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

            SetNextSuspensionPopupCentered();
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            const float popupMargin       = 32.0f * uiScale;
            const float popupWidth        = std::min(520.0f * uiScale, viewport->WorkSize.x - popupMargin);
            const float popupHeight       = std::min(430.0f * uiScale, viewport->WorkSize.y - popupMargin);
            ImGui::SetNextWindowSize(ImVec2(std::max(1.0f, popupWidth), std::max(1.0f, popupHeight)), ImGuiCond_Always);
            if (!ImGui::BeginPopupModal("調整項目の説明##SuspensionUI",
                                        nullptr,
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize
                                            | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
            {
                return;
            }
            ImGui::SetWindowFontScale(uiScale);

            ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f), "%s", help->title);
            ImGui::Separator();
            ImGui::TextWrapped("%s", help->description);

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.5f, 0.9f, 0.6f, 1.0f), "数値を低くすると");
            ImGui::TextWrapped("%s", help->lowerEffect);

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "数値を高くすると");
            ImGui::TextWrapped("%s", help->higherEffect);

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "注意点");
            ImGui::TextWrapped("%s", help->caution);

            ImGui::Separator();
            const bool closeByGamepad = ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
            if (ImGui::Button("閉じる", ImVec2(120.0f * uiScale, 0.0f)) || closeByGamepad)
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            ImGui::TextDisabled("Bボタンでも閉じられます");
            ImGui::EndPopup();
        }

        /// <summary>
        /// サスペンション調整・プリセット保存用のImGuiウィンドウを描画する
        /// </summary>
        void SuspensionUI::DrawImGui()
        {
            if (!IsExistence() || !IsActive() || !m_pCar)
            {
                return;
            }

            // XboxのView／Backボタンなら、タブにフォーカスがなくても開閉できる。
            const bool hasOpenPopup =
                ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
            if (!hasOpenPopup && ImGui::IsKeyPressed(ImGuiKey_GamepadBack, false))
            {
                SetDrawerOpen(!m_isDrawerOpen);
            }
            if (!hasOpenPopup && m_isDrawerOpen && ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false))
            {
                SetDrawerOpen(false);
            }

            constexpr float ANIMATION_SPEED = 5.0f;

            ImGuiViewport* viewport      = ImGui::GetMainViewport();
            const float uiScale          = CalculateSuspensionUiScale(*viewport);
            const float drawerBaseWidth  = 520.0f * uiScale;
            const float drawerBaseHeight = 760.0f * uiScale;
            const float tabWidth         = 64.0f * uiScale;
            const float tabHeight        = 144.0f * uiScale;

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

            PushSuspensionUiStyle(uiScale);

            // パネルと一緒に動く開閉タブ。閉じている間も画面右端にこの部分だけが残る。
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos(ImVec2(drawerX - tabWidth, tabY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(tabWidth, tabHeight), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            constexpr ImGuiWindowFlags tabFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove
                                                  | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar
                                                  | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;
            if (ImGui::Begin(m_drawerTabName.c_str(), nullptr, tabFlags))
            {
                ImGui::SetWindowFontScale(uiScale);
                // チャコールのカードにオレンジのラインを添え、ゲームメニューらしい開閉タブにする。
                const char* tabLabel = m_isDrawerOpen ? "＞\n\n閉じる\n\nVIEW" : "＜\n\n調整\n\nVIEW";
                const ImVec2 tabMin  = ImGui::GetCursorScreenPos();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.21f, 0.23f, 0.98f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.34f, 0.30f, 0.27f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.84f, 0.34f, 0.05f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.72f, 0.73f, 0.75f, 0.75f));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f * uiScale);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
                if (ImGui::Button(tabLabel, ImVec2(tabWidth, tabHeight)))
                {
                    SetDrawerOpen(!m_isDrawerOpen);
                }
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(4);

                // 左端の細いラインを常に見せ、閉じているときも調整メニューの位置を伝える。
                ImGui::GetWindowDrawList()->AddRectFilled(
                    ImVec2(tabMin.x + 5.0f * uiScale, tabMin.y + 16.0f * uiScale),
                    ImVec2(tabMin.x + 9.0f * uiScale, tabMin.y + tabHeight - 16.0f * uiScale),
                    IM_COL32(242, 111, 25, 255),
                    2.0f * uiScale);
            }
            ImGui::End();
            ImGui::PopStyleVar();

            // 完全に格納された後は、画面外の本体ウィンドウを生成しない。
            if (m_drawerOpenAmount <= 0.0f)
            {
                PopSuspensionUiStyle();
                return;
            }

            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos(ImVec2(drawerX, drawerY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(drawerWidth, drawerHeight), ImGuiCond_Always);
            const bool focusDrawerThisFrame = std::exchange(m_focusDrawerOnNextFrame, false);
            if (focusDrawerThisFrame)
            {
                ImGui::SetNextWindowFocus();
            }
            constexpr ImGuiWindowFlags drawerFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove
                                                     | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse
                                                     | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
                                                     | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;
            if (!ImGui::Begin(m_uiFunctionName.c_str(), nullptr, drawerFlags))
            {
                ImGui::End();
                PopSuspensionUiStyle();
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
            ImGui::TextDisabled("走行しながら足回りの変化を確認できます");
            ImGui::Separator();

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
            ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f), "プリセット");
            const float presetSpacing = ImGui::GetStyle().ItemSpacing.x;
            const float presetWidth   = (ImGui::GetContentRegionAvail().x - presetSpacing * 2.0f) / 3.0f;
            for (std::size_t index = 0; index < m_presets.presets.size(); ++index)
            {
                const Data::SuspensionPresetSlot& slot = m_presets.presets[index];
                const bool selected                    = index == m_selectedPresetIndex;
                const bool active                      = index == m_presets.activePresetIndex;
                const char* stateText                  = !slot.used ? "空き" : (active ? "使用中" : "保存済み");
                const std::string cardLabel            = slot.name + "\n" + stateText;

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

                if (ImGui::Button(cardLabel.c_str(), ImVec2(presetWidth, 54.0f * uiScale)))
                {
                    // 選択だけでは設定を変更せず、保存先または読込元を切り替える。
                    m_selectedPresetIndex = index;
                }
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
                    m_selectedSection = section;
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

            bool changed                = false;
            bool openHelpPopupRequested = false;
            const auto drawTuningRow    = [this, &changed, &openHelpPopupRequested, uiScale](const char* label,
                                                                                          auto&& drawValue,
                                                                                          const char* lowLabel,
                                                                                          const char* highLabel,
                                                                                          TuningHelpItem helpItem)
            {
                ImGui::TableNextRow(ImGuiTableRowFlags_None, 54.0f * uiScale);
                ImGui::PushID(label);

                ImGui::TableSetColumnIndex(0);
                ImGui::AlignTextToFramePadding();
                ImGui::TextWrapped("%s", label);

                ImGui::TableSetColumnIndex(1);
                ImGui::SetNextItemWidth(-1.0f);
                changed |= drawValue();
                const float scaleStartX = ImGui::GetCursorPosX();
                const float scaleWidth  = ImGui::GetContentRegionAvail().x;
                ImGui::TextDisabled("%s", lowLabel);
                ImGui::SameLine();
                ImGui::SetCursorPosX(scaleStartX + scaleWidth - ImGui::CalcTextSize(highLabel).x);
                ImGui::TextDisabled("%s", highLabel);

                ImGui::TableSetColumnIndex(2);
                if (ImGui::Button("説明", ImVec2(56.0f * uiScale, 36.0f * uiScale)))
                {
                    m_selectedHelpItem     = helpItem;
                    openHelpPopupRequested = true;
                }
                ImGui::PopID();
            };

            const auto beginTuningTable = [uiScale]()
            {
                const bool began =
                    ImGui::BeginTable("##TuningTable", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp);
                if (began)
                {
                    ImGui::TableSetupColumn("項目", ImGuiTableColumnFlags_WidthFixed, 150.0f * uiScale);
                    ImGui::TableSetupColumn("調整", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("情報", ImGuiTableColumnFlags_WidthFixed, 64.0f * uiScale);
                }
                return began;
            };

            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f * uiScale);
            const bool tuningChildVisible = ImGui::BeginChild("##TuningPanel",
                                                              ImVec2(0.0f, -142.0f * uiScale),
                                                              ImGuiChildFlags_Borders,
                                                              ImGuiWindowFlags_None);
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
                        ImGui::TextColored(ImVec4(0.82f, 0.31f, 0.04f, 1.00f),
                                           front ? "フロントサスペンション" : "リアサスペンション");
                        ImGui::TextDisabled("値は現在の車へリアルタイムで反映されます");
                        ImGui::Separator();
                        ImGui::PushID(front ? "Front" : "Rear");
                        if (beginTuningTable())
                        {
                            drawTuningRow(
                                "スプリングレート",
                                [&tuning]()
                                {
                                    return DrawSpringRateSlider(tuning.springStiffness);
                                },
                                "ソフト",
                                "ハード",
                                TuningHelpItem::SPRING_STIFFNESS);
                            drawTuningRow(
                                "サスペンションストローク",
                                [&tuning]()
                                {
                                    return DrawSuspensionStrokeSlider(tuning.strokeLength);
                                },
                                "短い",
                                "長い",
                                TuningHelpItem::SUSPENSION_STROKE);
                            drawTuningRow(
                                "コンプレッション",
                                [&tuning]()
                                {
                                    return DrawTuningLevelSlider(tuning.compressionDamping, 0.0f, 1000.0f);
                                },
                                "弱い",
                                "強い",
                                TuningHelpItem::COMPRESSION_DAMPING);
                            drawTuningRow(
                                "リバウンド",
                                [&tuning]()
                                {
                                    return DrawTuningLevelSlider(tuning.reboundDamping, 0.0f, 1500.0f);
                                },
                                "弱い",
                                "強い",
                                TuningHelpItem::REBOUND_DAMPING);
                            drawTuningRow(
                                "バンプストップクリアランス",
                                [&tuning]()
                                {
                                    return DrawBumpStopClearanceSlider(tuning.bumpStopStartRatio, tuning.strokeLength);
                                },
                                "早く作動",
                                "遅く作動",
                                TuningHelpItem::BUMP_STOP_START_RATIO);
                            drawTuningRow(
                                "バンプラバーの硬さ",
                                [&tuning]()
                                {
                                    return DrawTuningLevelSlider(tuning.bumpStopMaxForce, 0.0f, 10000.0f);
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
                        ImGui::TextDisabled("前後の効き具合から旋回時の姿勢を調整します");
                        ImGui::Separator();
                        ImGui::PushID("AntiRoll");
                        if (beginTuningTable())
                        {
                            drawTuningRow(
                                "フロントスタビライザー",
                                [this]()
                                {
                                    return DrawTuningLevelSlider(m_tuningProfile.antiRoll.frontStiffness,
                                                                 0.0f,
                                                                 2000.0f);
                                },
                                "弱い",
                                "強い",
                                TuningHelpItem::FRONT_ANTI_ROLL_STIFFNESS);
                            drawTuningRow(
                                "リアスタビライザー",
                                [this]()
                                {
                                    return DrawTuningLevelSlider(m_tuningProfile.antiRoll.rearStiffness, 0.0f, 2000.0f);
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

            if (changed)
            {
                ApplySettings();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "変更した設定を現在の車へ反映しました。";
            }
            if (openHelpPopupRequested)
            {
                ImGui::OpenPopup("調整項目の説明##SuspensionUI");
            }

            ImGui::Separator();
            const float actionSpacing = ImGui::GetStyle().ItemSpacing.x;
            const float actionWidth   = (ImGui::GetContentRegionAvail().x - actionSpacing * 2.0f) / 3.0f;
            if (ImGui::Button("初期設定に戻す", ImVec2(actionWidth, 36.0f * uiScale)))
            {
                m_tuningProfile     = Data::SuspensionSettingsIO::GetDefaultProfile();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "初期設定を適用しました。保存するとプリセットへ反映されます。";
                ApplySettings();
            }
            ImGui::SameLine();
            if (ImGui::Button("選択中プリセットへ保存", ImVec2(actionWidth, 36.0f * uiScale)))
            {
                m_returnToTitleAfterOverwrite = false;
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("プリセットの上書き##SuspensionUI");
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
                    ImGui::OpenPopup("未保存設定の破棄##SuspensionUI");
                }
                else
                {
                    (void)LoadSelectedPreset();
                }
            }
            ImGui::EndDisabled();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.92f, 0.42f, 0.08f, 1.00f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.58f, 0.16f, 1.00f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.82f, 0.30f, 0.03f, 1.00f));
            if (ImGui::Button("保存してタイトルに戻る", ImVec2(-1.0f, 44.0f * uiScale)))
            {
                m_returnToTitleAfterOverwrite = true;
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("プリセットの上書き##SuspensionUI");
                }
                else if (SaveSelectedPreset())
                {
                    m_returnToTitleRequest        = true;
                    m_returnToTitleAfterOverwrite = false;
                }
            }
            ImGui::PopStyleColor(3);
            ImGui::TextDisabled("View: 開閉   十字キー: 移動・調整   A: 決定   B: 戻る");

            SetNextSuspensionPopupCentered();
            if (ImGui::BeginPopupModal("プリセットの上書き##SuspensionUI",
                                       nullptr,
                                       ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove
                                           | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
            {
                ImGui::SetWindowFontScale(uiScale);
                ImGui::Text("現在の設定で%sを上書きしますか？", m_presets.presets[m_selectedPresetIndex].name.c_str());
                if (ImGui::Button("上書きする", ImVec2(120.0f * uiScale, 0.0f)))
                {
                    if (SaveSelectedPreset() && m_returnToTitleAfterOverwrite)
                    {
                        m_returnToTitleRequest = true;
                    }
                    m_returnToTitleAfterOverwrite = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                const bool cancelByGamepad = ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
                if (ImGui::Button("キャンセル", ImVec2(120.0f * uiScale, 0.0f)) || cancelByGamepad)
                {
                    m_returnToTitleAfterOverwrite = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            SetNextSuspensionPopupCentered();
            if (ImGui::BeginPopupModal("未保存設定の破棄##SuspensionUI",
                                       nullptr,
                                       ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove
                                           | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
            {
                ImGui::SetWindowFontScale(uiScale);
                ImGui::Text("未保存の変更を破棄して%sを読み込みますか？",
                            m_presets.presets[m_selectedPresetIndex].name.c_str());
                if (ImGui::Button("破棄して読み込む", ImVec2(140.0f * uiScale, 0.0f)))
                {
                    (void)LoadSelectedPreset();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                const bool cancelByGamepad = ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
                if (ImGui::Button("キャンセル", ImVec2(120.0f * uiScale, 0.0f)) || cancelByGamepad)
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            DrawTuningHelpPopup(uiScale);

            ImGui::End();
            PopSuspensionUiStyle();
        }

        bool SuspensionUI::ConsumeReturnToTitleRequest()
        {
            return std::exchange(m_returnToTitleRequest, false);
        }
    }  // namespace Object
}  // namespace Game
