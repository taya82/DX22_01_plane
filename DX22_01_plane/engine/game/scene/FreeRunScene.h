#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/SuspensionTuningProfile.h"

namespace Game
{
    namespace Component
    {
        class SuspensionComponent;
    }

    namespace Scene
    {
        class FreeRunScene : public BaseScene
        {
            TYPE_INFO(FreeRunScene, &BaseScene::s_typeInfo);

        private:
            my::observer_ptr<Component::SuspensionComponent> m_pSuspension;
            Data::SuspensionTuningProfile m_tuningProfile;
            bool m_hasUnsavedChanges = false;
            bool m_startTimeAttack   = false;
            std::string m_tuningStatus;

            std::string m_tuningUIName;

        private:
            void OnInitialize() override;
            void OnFinalize() override;
            void OnUpdate() override;

            void ApplySuspensionSettings();
            void LoadSuspensionSettings();
            [[nodiscard]] bool SaveSuspensionSettings();

            void DrawSuspensionTuningUI();

        public:
            FreeRunScene();

            void Draw() override;
        };
    }  // namespace Scene
}  // namespace Game
