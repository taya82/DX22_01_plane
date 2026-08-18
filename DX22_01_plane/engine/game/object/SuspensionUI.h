#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/SuspensionTuningProfile.h"

namespace Game
{
    namespace Component
    {
        class SuspensionComponent;
    }

    namespace Object
    {
        /// <summary>
        /// フリー走行でサスペンションを調整・保存するゲーム用UI
        /// </summary>
        class SuspensionUI : public GameObject
        {
            TYPE_INFO(SuspensionUI, &GameObject::s_typeInfo);

        private:
            my::observer_ptr<Component::SuspensionComponent> m_pSuspension;
            Data::SuspensionTuningProfile m_tuningProfile;

            bool m_hasUnsavedChanges      = false;
            bool m_startTimeAttackRequest = false;
            std::string m_statusMessage;
            std::string m_uiFunctionName;

        private:
            void DrawImGui();
            void ApplySettings();
            void LoadSettings();
            [[nodiscard]] bool SaveSettings();

        public:
            SuspensionUI(Core::Layer layer,
                         my::observer_ptr<Component::SuspensionComponent> suspension);
            ~SuspensionUI() override;

            void Initialize() override;
            void Finalize() override;

            /// <summary>
            /// タイムアタック開始要求を1回だけ取得する
            /// </summary>
            [[nodiscard]] bool ConsumeStartTimeAttackRequest();
        };
    }  // namespace Object
}  // namespace Game
