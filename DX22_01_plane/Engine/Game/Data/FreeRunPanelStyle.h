#pragma once

#include <algorithm>
#include <string>

#include "Engine/System/UI/Renderer.h"

namespace Game::Object::FreeRunPanelStyle
{
    inline const std::string FONT_NAME     = "SuspensionTuningPanel";
    inline constexpr int STYLE_COLOR_COUNT = 25;
    inline constexpr int STYLE_VAR_COUNT   = 13;
    inline constexpr float HUD_MARGIN      = 16.0f;

    /// <summary>
    /// フリーランのパネルで使用するフォントを登録する
    /// </summary>
    inline void RegisterFont()
    {
        // 字体・英数字の補正倍率は、このUIのデザインとして指定する。
        System::UI::RegisterFont(FONT_NAME,
                                 {
                                     {"Assets/Font/Teko-SemiBold.otf", 1.75f, {0x0080, 0xFFFF}},
                                     {"Assets/Font/Corporate-Logo-Bold-ver3.otf", 1.0f, {}},
                                 });
    }

    /// <summary>
    /// フリーランのパネルに共通するゲーム用の配色と余白を設定する
    /// </summary>
    /// <param name="uiScale">UIのスケール</param>
    inline void PushStyle(float uiScale)
    {
        ImGui::PushFont(System::UI::GetFont(FONT_NAME), 16.0f);

        // 背景・枠・文字の基本色。
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.24f, 0.25f, 0.27f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.30f, 0.31f, 0.33f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.27f, 0.28f, 0.30f, 0.99f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.62f, 0.42f, 0.25f, 0.90f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.94f, 0.94f, 0.95f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImVec4(0.66f, 0.67f, 0.70f, 1.00f));

        // ボタン・スライダー・選択項目の操作状態ごとの色。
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

        // ナビゲーション・一覧・モーダルの補助色。
        ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(1.00f, 0.43f, 0.05f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.48f, 0.49f, 0.51f, 0.90f));
        ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.27f, 0.28f, 0.30f, 0.78f));
        ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.33f, 0.34f, 0.36f, 0.78f));
        ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.05f, 0.05f, 0.06f, 0.72f));
        ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(0.70f, 0.27f, 0.04f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0.92f, 0.41f, 0.07f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, ImVec4(0.56f, 0.23f, 0.06f, 1.00f));

        // ウィンドウの余白・角丸・枠線。
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * uiScale, 16.0f * uiScale));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f * uiScale);

        const float borderThickness = 3.5f * uiScale;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, borderThickness);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, borderThickness);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, borderThickness);

        // 各コントロールの余白と角丸。
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f * uiScale, 7.0f * uiScale));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f * uiScale);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(9.0f * uiScale, 8.0f * uiScale));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(7.0f * uiScale, 5.0f * uiScale));
        // --- 項目一覧：選択中の調整対象をスクロール領域に表示 ---
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f * uiScale);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 12.0f * uiScale);
        ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f * uiScale);
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 8.0f * uiScale);
    }

    /// <summary>
    /// フリーランのパネルに共通するゲーム用の配色と余白を解除する
    /// </summary>
    inline void PopStyle()
    {
        ImGui::PopStyleVar(STYLE_VAR_COUNT);
        ImGui::PopStyleColor(STYLE_COLOR_COUNT);
        ImGui::PopFont();
    }

    /// <summary>
    /// 次に描画するポップアップをメインウィンドウの中央へ固定する
    /// </summary>
    inline void SetNextPopupCentered()
    {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        const ImVec2 center(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y + viewport->WorkSize.y * 0.5f);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    }

    /// <summary>
    ///  ゲームの標準解像度1280x720を基準に、現在のウィンドウへ収まるUI倍率を求める
    /// </summary>
    /// <param name="viewport">対象のビューポート</param>
    /// <returns>計算されたUIスケール</returns>
    [[nodiscard]] inline float CalculateScale(const ImGuiViewport& viewport)
    {
        constexpr float REFERENCE_WIDTH  = 1280.0f;
        constexpr float REFERENCE_HEIGHT = 720.0f;
        constexpr float MINIMUM_SCALE    = 0.65f;
        constexpr float MAXIMUM_SCALE    = 2.00f;

        const float widthScale  = viewport.WorkSize.x / REFERENCE_WIDTH;
        const float heightScale = viewport.WorkSize.y / REFERENCE_HEIGHT;
        return std::clamp((std::min)(widthScale, heightScale), MINIMUM_SCALE, MAXIMUM_SCALE);
    }
}  // namespace Game::Object::FreeRunPanelStyle
