#pragma once

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <format>
#include <string>
#include <string_view>

#include "Engine/System/UI/Renderer.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 走行HUD、リザルト、ステージ選択に共通する座標変換、配色、タイムの書式。
        /// 見た目はSuspensionTuningPanelと揃える
        /// </summary>
        namespace TimeAttackCanvas
        {
            inline constexpr char FONT_NAME[] = "TimeAttack";

            // SuspensionTuningPanelの配色・形状と同じ値(右はパネル側での対応先)
            inline constexpr ImU32 CARD          = IM_COL32(61, 64, 69, 250);     // WindowBg
            inline constexpr ImU32 BORDER        = IM_COL32(158, 107, 64, 230);   // Border
            inline constexpr ImU32 WHITE         = IM_COL32(240, 240, 242, 255);  // Text
            inline constexpr ImU32 MUTED         = IM_COL32(168, 171, 179, 255);  // TextDisabled
            inline constexpr ImU32 HEADING       = IM_COL32(209, 79, 10, 255);    // 見出し
            inline constexpr ImU32 ACCENT        = IM_COL32(240, 125, 31, 255);   // 選択中ボタン
            inline constexpr ImU32 SEPARATOR     = IM_COL32(122, 125, 130, 230);  // Separator
            inline constexpr float CARD_ROUNDING = 14.0f;                         // WindowRounding
            inline constexpr float CARD_BORDER   = 3.5f;                          // WindowBorderSize

            /// <summary>
            /// 走行HUDとリザルトでサスペンションパネルと同じ字体を使用する。
            /// 英数字はTeko、それ以外(ステージ名の日本語など)はCorporate Logoで描画する
            /// </summary>
            inline void RegisterFont()
            {
                System::UI::RegisterFont(FONT_NAME,
                                         {
                                             {"Assets/Font/Teko-SemiBold.otf", 1.0f, {0x0080, 0xFFFF}},
                                             {"Assets/Font/Corporate-Logo-Bold-ver3.otf", 1.0f, {}},
                                         });
            }

            /// <summary>
            /// 時間をフォーマットする
            /// </summary>
            /// <param name="seconds">秒</param>
            /// <returns>フォーマットされた時間</returns>
            inline std::string FormatTime(double seconds)
            {
                const auto ms = static_cast<long long>(std::llround(seconds * 1000.0));
                return std::format("{:02}:{:02}.{:03}", ms / 60000, ms / 1000 % 60, ms % 1000);
            }

            /// <summary>
            /// UIのキャンバス
            /// </summary>
            struct Canvas
            {
                ImGuiViewport* view = ImGui::GetMainViewport();
                ImVec2 origin       = view->Pos;
                ImDrawList* draw    = ImGui::GetForegroundDrawList(view);
                ImFont* font        = System::UI::GetFont(FONT_NAME);
                float scale         = (std::min)(view->Size.x / 1280.0f, view->Size.y / 720.0f);
                bool shadow         = true;

                /// <summary>
                /// 位置を変換する
                /// </summary>
                /// <param name="x">X座標</param>
                /// <param name="y">Y座標</param>
                /// <returns>変換された位置</returns>
                ImVec2 Point(float x, float y) const
                {
                    return {origin.x + x * scale, origin.y + y * scale};
                }

                /// <summary>
                /// サスペンションパネルと同じ、枠付きの角丸カードを描画する
                /// </summary>
                /// <param name="left">左端のX座標</param>
                /// <param name="top">上端のY座標</param>
                /// <param name="right">右端のX座標</param>
                /// <param name="bottom">下端のY座標</param>
                void DrawCard(float left, float top, float right, float bottom) const
                {
                    const ImVec2 topLeft     = Point(left, top);
                    const ImVec2 bottomRight = Point(right, bottom);
                    draw->AddRectFilled(topLeft, bottomRight, CARD, CARD_ROUNDING * scale);
                    draw->AddRect(topLeft, bottomRight, BORDER, CARD_ROUNDING * scale, 0, CARD_BORDER * scale);
                }

                /// <summary>
                /// カード内の見出しや区切りに使う水平線を描画する
                /// </summary>
                /// <param name="left">左端のX座標</param>
                /// <param name="right">右端のX座標</param>
                /// <param name="y">Y座標</param>
                void DrawSeparator(float left, float right, float y) const
                {
                    draw->AddLine(Point(left, y), Point(right, y), SEPARATOR, scale);
                }

                /// <summary>
                /// テキストの描画幅を求める
                /// </summary>
                /// <param name="size">サイズ</param>
                /// <param name="value">値</param>
                /// <returns>画面上の幅 [px]</returns>
                float TextWidth(float size, std::string_view value) const
                {
                    ImFont* face = font ? font : ImGui::GetFont();
                    return face->CalcTextSizeA(size * scale, FLT_MAX, 0.0f, value.data(), value.data() + value.size()).x;
                }

                /// <summary>
                /// テキストを描画する
                /// </summary>
                /// <param name="pos">位置</param>
                /// <param name="size">サイズ</param>
                /// <param name="color">色</param>
                /// <param name="value">値</param>
                /// <param name="centered">中央揃え</param>
                void Text(ImVec2 pos, float size, ImU32 color, std::string_view value, bool centered = false) const
                {
                    ImFont* face    = font ? font : ImGui::GetFont();
                    const char* end = value.data() + value.size();
                    if (centered)
                    {
                        pos.x -= TextWidth(size, value) * 0.5f;
                    }
                    if (shadow)
                    {
                        draw->AddText(face, size * scale, {pos.x + scale, pos.y + scale}, IM_COL32(0, 0, 0, 160), value.data(), end);
                    }
                    draw->AddText(face, size * scale, pos, color, value.data(), end);
                }

                /// <summary>
                /// 時間を「MM:SS.mmm」の形式で描画する。
                /// Tekoのコロンは点の間隔が狭く1つの点に見えるため、ピリオドを縦に2つ並べてコロンにする
                /// </summary>
                /// <param name="pos">位置</param>
                /// <param name="size">サイズ</param>
                /// <param name="color">色</param>
                /// <param name="seconds">秒</param>
                void DrawTime(ImVec2 pos, float size, ImU32 color, double seconds) const
                {
                    // ピリオドを持ち上げる量(フォントサイズに対する比率)。2つの点が数字の高さの中央に並ぶ。
                    constexpr float LOWER_DOT_RAISE = 0.09f;
                    constexpr float UPPER_DOT_RAISE = 0.266f;

                    const std::string time         = FormatTime(seconds);
                    const std::size_t colon        = time.find(':');
                    const std::string_view minutes = std::string_view(time).substr(0, colon);
                    const std::string_view rest    = std::string_view(time).substr(colon + 1);

                    const float dotX = pos.x + TextWidth(size, minutes);
                    Text(pos, size, color, minutes);
                    Text({dotX, pos.y - size * scale * LOWER_DOT_RAISE}, size, color, ".");
                    Text({dotX, pos.y - size * scale * UPPER_DOT_RAISE}, size, color, ".");
                    Text({dotX + TextWidth(size, "."), pos.y}, size, color, rest);
                }
            };
        }  // namespace TimeAttackCanvas
    }  // namespace Object
}  // namespace Game
