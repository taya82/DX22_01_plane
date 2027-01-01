#pragma once

#include <string_view>

namespace Game
{
    namespace Scene
    {
        inline constexpr std::string_view NONE               = "";
        inline constexpr std::string_view TITLE_SCENE        = "TitleScene";
        inline constexpr std::string_view STAGE_SELECT_SCENE = "StageSelectScene";
        inline constexpr std::string_view GAME_SCENE         = "GameScene";
        inline constexpr std::string_view FREE_RUN_SCENE     = "FreeRunScene";
        inline constexpr std::string_view PAUSE_SCENE        = "PauseScene";
        inline constexpr std::string_view STAGE01_SCENE      = "Stage01Scene";
        inline constexpr std::string_view STAGE02_SCENE      = "Stage02Scene";
        inline constexpr std::string_view STAGE03_SCENE      = "Stage03Scene";
        inline constexpr std::string_view RESULT_SCENE       = "ResultScene";
        inline constexpr std::string_view LOAD_SCENE         = "LoadScene";
    }  // namespace Scene
}  // namespace Game