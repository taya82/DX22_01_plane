#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/State/CarDriveState.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class MeshRenderer;

        /// <summary>
        /// 走行状態と入力方向に合わせてテールランプを点灯するコンポーネント
        /// </summary>
        class CarLight : public Component
        {
            TYPE_INFO(CarLight, &Component::s_typeInfo);

        public:
            using Component::Component;

            void RefreshModelNodes();
            void UpdateTailLamps(State::CarDriveState::State state, State::CarDriveState::Input input);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            my::observer_ptr<MeshRenderer> m_pMeshRenderer;

            // 左右のテールランプで共用する点灯用マテリアル
            std::shared_ptr<Graphics::Assets::Material> m_tailLampMaterial;
            std::vector<std::size_t> m_tailLampNodeIndices;
        };
    }  // namespace Component
}  // namespace Game
