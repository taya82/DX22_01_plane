#pragma once

#include <cstddef>
#include <my/observer_ptr.h>
#include <string>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/SuspensionTuningProfile.h"

namespace Game
{
    namespace Component
    {
        class Suspension;
    }

    namespace Object
    {
        /// <summary>
        /// フリー走行でサスペンションを調整・保存するゲーム用UI
        /// </summary>
        class SuspensionUI : public GameObject
        {
            TYPE_INFO(SuspensionUI, &GameObject::s_typeInfo);

        public:
            SuspensionUI(Core::Layer layer, my::observer_ptr<Component::Suspension> suspension);
            ~SuspensionUI() override;

            void Initialize() override;
            void Finalize() override;

            /// <summary>
            /// タイムアタック開始要求を1回だけ取得する
            /// </summary>
            [[nodiscard]] bool ConsumeStartTimeAttackRequest();

        private:
            enum class TuningHelpItem
            {
                NONE,
                SPRING_STIFFNESS,
                COMPRESSION_DAMPING,
                REBOUND_DAMPING,
                BUMP_STOP_START_RATIO,
                BUMP_STOP_MAX_FORCE,
                WHEEL_MAX_FORCE,
                FRONT_ANTI_ROLL_STIFFNESS,
                REAR_ANTI_ROLL_STIFFNESS,
                ANTI_ROLL_MAX_FORCE,
            };

            enum class TuningSection
            {
                FRONT,
                REAR,
                ANTI_ROLL,
            };

        private:
            my::observer_ptr<Component::Suspension> m_pSuspension;
            Data::SuspensionPresetCollection m_presets;
            Data::SuspensionTuningProfile m_tuningProfile;
            std::size_t m_selectedPresetIndex = 0;

            bool m_hasUnsavedChanges          = false;
            bool m_startTimeAttackRequest     = false;
            bool m_startAfterOverwrite        = false;
            bool m_isDrawerOpen               = false;
            bool m_focusDrawerOnNextFrame     = false;
            float m_drawerOpenAmount          = 0.0f;
            TuningHelpItem m_selectedHelpItem = TuningHelpItem::NONE;
            TuningSection m_selectedSection   = TuningSection::FRONT;
            std::string m_statusMessage;
            std::string m_uiFunctionName;
            std::string m_drawerTabName;

        private:
            void DrawImGui();
            void DrawTuningHelpPopup(float uiScale);
            void ApplySettings();
            void LoadSettings();
            void SetDrawerOpen(bool open);
            [[nodiscard]] bool LoadSelectedPreset();
            [[nodiscard]] bool SaveSelectedPreset();
        };
    }  // namespace Object
}  // namespace Game
