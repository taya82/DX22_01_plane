//インクルード=================================================
#include "SpeedMeter.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string_view>

#include "Car.h"
#include "Engine/Game/Data/TimeAttackCanvas.h"

// API
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            using TimeAttackCanvas::Canvas;

            constexpr float DIAL_MAX_KMH    = 240.0f;
            constexpr float RADIUS          = 76.0f;
            constexpr float DEG_TO_RAD      = std::numbers::pi_v<float> / 180.0f;
            constexpr float IMPACT_DURATION = 0.30f;  // 衝撃から余震が収まるまでの時間 [秒]

            /// <summary>
            /// 停車中や細かな凹凸による振動を除き、加速度に応じた移動量を求める
            /// </summary>
            /// <param name="acceleration">平滑化した車体の加速度 [m/s²]</param>
            /// <param name="gain">加速度あたりの移動量 [px/(m/s²)]</param>
            /// <returns>基準解像度での移動量 [px]</returns>
            float CalculateSway(float acceleration, float gain)
            {
                constexpr float DEAD_ZONE  = 0.6f;
                constexpr float MAX_OFFSET = 7.0f;
                const float magnitude      = (std::max)(0.0f, std::abs(acceleration) - DEAD_ZONE);
                return std::copysign((std::min)(magnitude * gain, MAX_OFFSET), acceleration);
            }

            // 画面左から時計回りに、1 km/h につき1度進む。
            constexpr float Angle(float kmh)
            {
                return (kmh - 190.0f) * DEG_TO_RAD;
            }

            /// <summary>
            /// メーターの中心を軸に左側を奥へ傾け、今回追加した頂点だけを透視投影する
            /// </summary>
            /// <param name="ui">メーターの描画先</param>
            /// <param name="firstVertex">描画前に記録した先頭頂点の位置</param>
            /// <param name="offset">傾きを適用した後の画面上の変位 [px]</param>
            /// <param name="yawDegrees">左側を奥へ傾ける角度 [度]</param>
            /// <param name="rollDegrees">画面上で時計回りに傾ける角度 [度]</param>
            void ApplyTilt(const Canvas& ui, int firstVertex, const DSMath::Vector2& offset, float yawDegrees, float rollDegrees)
            {
                constexpr float VIEW_DISTANCE = 270.0f;  // 基準解像度での視点からメーター中心までの距離 [px]
                const float cosYaw            = std::cos(yawDegrees * DEG_TO_RAD);
                const float depthScale        = std::sin(yawDegrees * DEG_TO_RAD) / (VIEW_DISTANCE * ui.scale);
                const float cosRoll           = std::cos(rollDegrees * DEG_TO_RAD);
                const float sinRoll           = std::sin(rollDegrees * DEG_TO_RAD);

                // ImGuiが文字位置をピクセル単位に丸めた後で、文字と円弧を同じ量だけ動かす。
                const ImVec2 center = ui.Point(offset.x, offset.y);
                auto& vertices      = ui.draw->VtxBuffer;
                for (int i = firstVertex; i < vertices.Size; ++i)
                {
                    auto& pos               = vertices[i].pos;
                    const float x           = pos.x - ui.origin.x;
                    const float y           = pos.y - ui.origin.y;
                    const float perspective = 1.0f / (1.0f - x * depthScale);
                    pos.x                   = center.x + (x * cosYaw * cosRoll - y * sinRoll) * perspective;
                    pos.y                   = center.y + (x * cosYaw * sinRoll + y * cosRoll) * perspective;
                }
            }

            /// <summary>
            /// 下地を塗らず、目盛りと車速に追従する円弧だけを描く
            /// </summary>
            void DrawDial(const Canvas& ui, float speedKmh)
            {
                const auto arc = [&ui](float radius, float from, float to, float width, ImU32 color)
                {
                    const int segments = static_cast<int>(std::ceil((to - from) / 3.0f));
                    ui.draw->PathArcTo(ui.origin, radius * ui.scale, Angle(from), Angle(to), segments);
                    ui.draw->PathStroke(color, width * ui.scale);
                };

                // 砂地でも細い線を見失わないように、輪郭にだけ薄い影を落とす。
                arc(RADIUS, 0, DIAL_MAX_KMH, 5.5f, IM_COL32(23, 24, 30, 45));
                arc(RADIUS, 0, 178, 2.5f, IM_COL32(255, 255, 255, 116));

                if (speedKmh > 0.0f)
                {
                    arc(RADIUS, 0, speedKmh, 4.5f, IM_COL32_WHITE);
                }

                // 高速域の色は白いゲージが伸びても残す。
                arc(RADIUS, 180, 198, 3.5f, IM_COL32(255, 168, 67, 213));
                arc(RADIUS, 200, 218, 3.5f, IM_COL32(255, 103, 48, 218));
                arc(RADIUS, 220, DIAL_MAX_KMH, 3.5f, IM_COL32(255, 64, 51, 226));

                for (int kmh = 0; kmh <= DIAL_MAX_KMH; kmh += 20)
                {
                    const float angle = Angle(static_cast<float>(kmh));
                    const float x     = std::cos(angle);
                    const float y     = std::sin(angle);
                    if (kmh % 60 == 0)
                    {
                        // 数字の位置には補助目盛りより長く太い主目盛りを入れる。
                        ui.draw->AddLine(ui.Point(x * 80, y * 80), ui.Point(x * 86, y * 86), IM_COL32(255, 255, 255, 225), 1.8f * ui.scale);
                        ui.Text(ui.Point(x * 99, y * 99 - 10), 21, IM_COL32(255, 255, 255, 205), std::to_string(kmh), true);
                    }
                    else
                    {
                        ui.draw->AddLine(ui.Point(x * 81, y * 81), ui.Point(x * 84, y * 84), IM_COL32(255, 255, 255, 160), ui.scale);
                    }
                }
            }

            /// <summary>
            /// 速度を大きく、単位と駆動方向を一回り小さく表示する
            /// </summary>
            void DrawReadout(const Canvas& ui, int speed, bool reverse)
            {
                // Tekoの「1」は幅が狭いため、桁ごとに中心を固定して加減速時の横揺れを防ぐ。
                constexpr float CENTER_X = -12.0f;
                constexpr float ADVANCE  = 25.0f;
                const std::string digits = std::to_string(speed);
                float x                  = CENTER_X - static_cast<float>(digits.size() - 1) * ADVANCE * 0.5f;
                for (const char& digit : digits)
                {
                    ui.Text(ui.Point(x, -49), 80, IM_COL32_WHITE, std::string_view(&digit, 1), true);
                    x += ADVANCE;
                }
                ui.Text(ui.Point(CENTER_X, 12), 24, IM_COL32(255, 255, 255, 230), "KM/H", true);
                ui.draw->AddLine(ui.Point(33, -27), ui.Point(33, 29), IM_COL32(255, 255, 255, 190), 1.5f * ui.scale);
                ui.Text(ui.Point(47, -19), 40, IM_COL32_WHITE, reverse ? "R" : "D", true);
            }
        }  // namespace

        /// <summary>
        /// 同じシーンを再読み込みしても描画登録が重複しないようにする
        /// </summary>
        void SpeedMeter::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "##SpeedMeter" + std::to_string(GetId());
        }

        void SpeedMeter::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          DrawImGui();
                                      });
        }

        void SpeedMeter::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
            m_sway = {};
        }

        /// <summary>
        /// 物理ステップごとの速度変化から、旋回・起伏による揺れと瞬間的な衝撃を分けて更新する
        /// </summary>
        void SpeedMeter::FixedUpdate()
        {
            GameObject::FixedUpdate();
            if (!m_pCar || !m_pCar->GetMotion())
            {
                m_sway = {};
                return;
            }

            constexpr float dt = Utility::Timer::FIXED_DELTA_TIME;
            const auto& motion = *m_pCar->GetMotion();
            const auto& change = motion.velocityChange;

            // 通常の制動より十分大きな前後・左右の速度変化だけを衝撃として扱う。着地の上下動は含めない。
            constexpr float IMPACT_START = 2.0f;          // 1ステップで衝撃とみなす速度変化 [m/s]
            constexpr float IMPACT_FULL  = 12.0f;         // 衝撃の強さが最大になる速度変化 [m/s]
            constexpr float SPEED_START  = 10.0f / 3.6f;  // 衝撃を感じ始める車速 [m/s]
            constexpr float SPEED_FULL   = 150.0f / 3.6f;
            constexpr float MAX_IMPACT   = 12.0f;  // 衝撃直後の最大変位 [px]
            const float planarChange     = std::hypot(change.x, change.z);
            m_sway.impactRemaining       = (std::max)(0.0f, m_sway.impactRemaining - dt);
            if (planarChange > IMPACT_START && motion.previousPlanarSpeed > SPEED_START)
            {
                // 高速でかすったときは弱くし、連続した接触ではより強い衝撃だけを採用する。
                const float speedRatio  = std::clamp((motion.previousPlanarSpeed - SPEED_START) / (SPEED_FULL - SPEED_START), 0.0f, 1.0f);
                const float changeRatio = std::clamp((planarChange - IMPACT_START) / (IMPACT_FULL - IMPACT_START), 0.0f, 1.0f);
                const float amplitude   = MAX_IMPACT * speedRatio * changeRatio;
                if (m_sway.impactRemaining == 0.0f || amplitude > m_sway.impact.Length())
                {
                    // 側面衝突はぶつかった側へ、正面衝突は上へ振る。
                    const DSMath::Vector2 direction(-change.x / planarChange, change.z / planarChange);
                    m_sway.impact          = direction * amplitude;
                    m_sway.impactRemaining = IMPACT_DURATION;
                }
            }

            // 前後の加減速は使わない。旋回方向に寄せ、車体が上に押し上げられたときは画面下へ沈める。
            constexpr float ACCEL_RESPONSE = 18.0f;  // 路面の細かな振動を抑える応答係数 [1/s]
            constexpr float SWAY_RESPONSE  = 14.0f;  // 目標位置へ追従する応答係数 [1/s]
            const float lateral            = planarChange > IMPACT_START ? 0.0f : change.x / dt;
            const DSMath::Vector2 acceleration(lateral, change.y / dt);
            m_sway.acceleration = DSMath::Vector2::Lerp(m_sway.acceleration, acceleration, 1.0f - std::exp(-ACCEL_RESPONSE * dt));
            const DSMath::Vector2 target(CalculateSway(m_sway.acceleration.x, 0.65f), CalculateSway(m_sway.acceleration.y, 0.35f));
            m_sway.offset = DSMath::Vector2::Lerp(m_sway.offset, target, 1.0f - std::exp(-SWAY_RESPONSE * dt));
        }

        /// <summary>
        /// 旋回・起伏による変位に発進時の揺れと衝突の余震を重ね、画面端の余白を確保する
        /// </summary>
        /// <returns>メーター全体の変位 [px]</returns>
        DSMath::Vector2 SpeedMeter::CalculateOffset() const
        {
            constexpr float MAX_LAUNCH_SHAKE = 2.5f;  // 発進時の上下の最大振幅 [px]
            constexpr float LIMIT            = 14.0f;

            // カメラが右・上に動くと画面内の車は左・下に動く。メーターも車と同じ向きに揺らす。
            const auto& shake = m_pCar->GetLaunchShake();
            auto offset       = m_sway.offset + DSMath::Vector2(-shake.x, shake.y) * MAX_LAUNCH_SHAKE;
            if (m_sway.impactRemaining > 0.0f)
            {
                const float remaining = m_sway.impactRemaining / IMPACT_DURATION;
                const float phase     = (1.0f - remaining) * 3.0f * std::numbers::pi_v<float>;
                const float wave      = remaining * remaining * remaining * std::cos(phase);
                offset += m_sway.impact * wave;
            }
            return {std::clamp(offset.x, -LIMIT, LIMIT), std::clamp(offset.y, -LIMIT, LIMIT)};
        }

        /// <summary>
        /// 数字には実測値を使い、円弧だけをフレームレートに依存せず滑らかに追従させる
        /// </summary>
        void SpeedMeter::LateUpdate()
        {
            GameObject::LateUpdate();

            // 固定更新後に車が復帰したフレームにも、復帰前の揺れを残さない。
            if (!m_pCar || !m_pCar->GetMotion())
            {
                m_sway = {};
            }

            constexpr float RESPONSE_SECONDS = 0.045f;
            const float kmh                  = m_pCar ? m_pCar->CalculatePlanarSpeedMps() * 3.6f : 0.0f;
            const float alpha                = 1.0f - std::exp(-API::Timer().GetDeltaTime() / RESPONSE_SECONDS);
            m_speedKmh                       = std::isfinite(kmh) ? static_cast<int>(std::round(std::clamp(kmh, 0.0f, 999.0f))) : 0;
            m_arcKmh                         = m_speedKmh == 0 ? 0.0f : std::lerp(m_arcKmh, (std::min)(kmh, DIAL_MAX_KMH), alpha);

            // 後退中でも前進入力で即座にDへ切り替える。前進中のブレーキではRにしない。
            using Drive      = State::CarDriveState::State;
            using Input      = State::CarDriveState::Input;
            const auto state = m_pCar ? m_pCar->GetDriveState() : Drive::Coasting;
            const auto input = m_pCar ? m_pCar->GetDriveInput() : Input::None;
            if (input == Input::Forward || state == Drive::Forward)
            {
                m_reverse = false;
            }
            else if (input == Input::Reverse && state == Drive::Reverse)
            {
                m_reverse = true;
            }
            else if (m_speedKmh == 0)
            {
                m_reverse = false;
            }
        }

        /// <summary>
        /// ポーズや調整メニューの背面に、画面右下を基準にしたメーターを描画する
        /// </summary>
        void SpeedMeter::DrawImGui() const
        {
            if (!IsActive() || !IsExistence() || !m_pCar || API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            auto* view = ImGui::GetMainViewport();
            Canvas ui {.view = view, .draw = ImGui::GetBackgroundDrawList(view)};
            if (ui.scale <= 0.0f)
            {
                return;
            }

            // 手前に広がる右端と下端に余白を残す。
            ui.origin           = {view->Pos.x + view->Size.x - 136.0f * ui.scale, view->Pos.y + view->Size.y - 118.0f * ui.scale};
            const auto offset   = CalculateOffset();
            const int dialStart = ui.draw->VtxBuffer.Size;
            DrawDial(ui, m_arcKmh);
            ApplyTilt(ui, dialStart, offset, 18.0f, 4.0f);

            // 速度と駆動方向は傾きを抑え、走行中も読み取りやすくする。
            const int readoutStart = ui.draw->VtxBuffer.Size;
            DrawReadout(ui, m_speedKmh, m_reverse);
            ApplyTilt(ui, readoutStart, offset, 10.0f, 2.5f);
        }
    }  // namespace Object
}  // namespace Game
