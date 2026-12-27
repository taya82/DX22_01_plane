#pragma once

#include <cstddef>
#include <external/ImGui/imgui.h>
#include <my/observer_ptr.h>
#include <string>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/SuspensionTuningProfile.h"
#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        class Car;

        /// <summary>
        /// フリー走行でサスペンションを調整・保存するゲーム用UI
        /// </summary>
        class SuspensionTuningPanel : public GameObject
        {
            TYPE_INFO(SuspensionTuningPanel, &GameObject::s_typeInfo);

        public:
            SuspensionTuningPanel(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

        public:
            // --- セッター ---

            void SetTarget(my::observer_ptr<Car> car)
            {
                m_pCar = car;
                ApplySettings();
            }

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            // --- UIの状態管理用列挙型 ---
            enum class TuningHelpItem
            {
                NONE,
                SPRING_STIFFNESS,
                SUSPENSION_STROKE,
                DAMPER_STRENGTH,
                BUMP_STOP_MAX_FORCE,
                FRONT_ANTI_ROLL_STIFFNESS,
                REAR_ANTI_ROLL_STIFFNESS,
            };

            // --- UIの状態管理用列挙型 ---
            enum class TuningSection
            {
                FRONT,
                REAR,
                ANTI_ROLL,
            };

        private:
            my::observer_ptr<Car> m_pCar;
            Data::SuspensionPresetCollection m_presets;
            Data::SuspensionTuningProfile m_tuningProfile;
            std::size_t m_selectedPresetIndex;

            bool m_hasUnsavedChanges;
            bool m_isDrawerOpen;
            bool m_focusDrawerOnNextFrame;
            bool m_cancelFocused = false;
            float m_drawerOpenAmount;
            ImGuiKey m_stickDirection = ImGuiKey_None;
            double m_nextStickRepeat  = 0.0;
            double m_nextTickTime     = 0.0;

            TuningHelpItem m_selectedHelpItem;
            float m_helpButtonCenterX;
            float m_helpButtonTopY;
            float m_tuningPanelScrollY;
            TuningSection m_selectedSection;

            std::string m_statusMessage;
            std::string m_uiFunctionName;
            std::string m_drawerTabName;

        private:
            void DrawImGui();
            void UpdateStickNavigation();
            void DrawTuningHelpPopup(float uiScale);

            void ApplySettings();
            void LoadSettings();
            void SetDrawerOpen(bool open);

            [[nodiscard]] bool LoadSelectedPreset();
            [[nodiscard]] bool SaveSelectedPreset();
        };
    }  // namespace Object
}  // namespace Game
