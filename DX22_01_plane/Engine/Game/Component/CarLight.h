#pragma once

#include <cstddef>
#include <memory>
#include <my/observer_ptr.h>
#include <vector>

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Object
    {
        class Car;
    }  // namespace Object

    namespace Component
    {
        class MeshRenderer;

        /// <summary>
        /// 走行状態と入力方向に合わせてテールランプを点灯するコンポーネント
        /// </summary>
        class CarLight : public CarComponent
        {
            TYPE_INFO(CarLight, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            void FixedUpdate() override;
            void OnVehicleReset() override;
            void OnVehicleModelChanged() override;

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;
            void OnDestroy() override;

        private:
            /// <summary>
            /// ランプの状態
            /// </summary>
            enum class LampState
            {
                Off,
                Brake,
                Reverse,
            };

        private:
            my::observer_ptr<const Game::Object::Car> m_pCar;
            my::observer_ptr<MeshRenderer> m_pMeshRenderer;

            // 左右のテールランプで点灯状態とマテリアルを共有する。
            LampState m_lampState = LampState::Off;
            std::shared_ptr<Graphics::Assets::Material> m_tailLampMaterial;
            std::vector<std::size_t> m_tailLampNodeIndices;

        private:
            void RefreshModelNodes();
            void ResetTailLamps();
            [[nodiscard]] LampState ResolveLampState() const;
            void UpdateTailLamps(LampState state);
        };
    }  // namespace Component
}  // namespace Game
