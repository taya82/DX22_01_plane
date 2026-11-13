#pragma once

#include <SimpleMath.h>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/scene/RenderLight.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// シーン単位の平行光源
        /// </summary>
        class DirectionalLight : public Component, public System::Scene::RenderLight
        {
            TYPE_INFO(DirectionalLight, &Component::s_typeInfo);

        public:
            explicit DirectionalLight(Game::Object::GameObject& owner) :
                Component(owner),
                System::Scene::RenderLight(Component::GetScene())
            {}

            /*
            * 概要：定数バッファに送る平行光源のデータ構造
            */
            using Data = System::Scene::DirectionalLightData;

        public:
            bool IsRenderEnabled() const override;
            Data GetLightData() const override
            {
                return m_data;
            }

        public:
            // ---- セッター ----

            void SetData(const Data& data)
            {
                m_data = data;
            }

        protected:
            void OnAwake() override;

        private:
            Data m_data;
        };
    }  // namespace Component
}  // namespace Game
