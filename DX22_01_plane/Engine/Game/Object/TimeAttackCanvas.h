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
        /// 走行HUDとリザルトに共通する座標変換、配色、タイムの書式
        /// </summary>
        namespace TimeAttackCanvas
        {
            inline constexpr char FONT_NAME[] = "TimeAttack";
            inline constexpr ImU32 INK        = IM_COL32(17, 28, 33, 228);
            inline constexpr ImU32 WHITE      = IM_COL32(250, 248, 237, 255);
            inline constexpr ImU32 CYAN       = IM_COL32(91, 231, 223, 255);
            inline constexpr ImU32 GOLD       = IM_COL32(255, 205, 96, 255);

            /// <summary>
            /// 走行HUDとリザルトで同じ数字用フォントを使用する
            /// </summary>
            inline void RegisterFont()
            {
                System::UI::RegisterFont(FONT_NAME, {{"Assets/Font/Teko-SemiBold.otf", 1.0f, {}}});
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
                ImDrawList* draw    = ImGui::GetForegroundDrawList(view);
                ImFont* font        = System::UI::GetFont(FONT_NAME);
                float scale         = (std::min)(view->Size.x / 1280.0f, view->Size.y / 720.0f);

                /// <summary>
                /// 位置を変換する
                /// </summary>
                /// <param name="x">X座標</param>
                /// <param name="y">Y座標</param>
                /// <returns>変換された位置</returns>
                ImVec2 Point(float x, float y) const
                {
                    return {view->Pos.x + x * scale, view->Pos.y + y * scale};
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
                        pos.x -= face->CalcTextSizeA(size * scale, FLT_MAX, 0.0f, value.data(), end).x * 0.5f;
                    }
                    draw->AddText(face, size * scale, {pos.x + scale, pos.y + scale}, IM_COL32(0, 0, 0, 160), value.data(), end);
                    draw->AddText(face, size * scale, pos, color, value.data(), end);
                }
            };
        }  // namespace TimeAttackCanvas
    }  // namespace Object
}  // namespace Game
