#pragma once

#include "UIObject.h"

namespace Game
{
    namespace Object
    {
        class Car;

        /// <summary>
        /// スピードメーターUIのゲームオブジェクト
        /// </summary>
        class SpeedMeter : public UIObject
        {
            TYPE_INFO(SpeedMeter, &UIObject::s_typeInfo);

        public:
            SpeedMeter(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, SpriteShaders shaders);

            void Update() override;

        public:
            // --- セッター ---

            void SetTextures(std::shared_ptr<const Graphics::Assets::TextureAsset> base,
                             std::shared_ptr<const Graphics::Assets::TextureAsset> needle);

            void SetTarget(my::observer_ptr<Car> car);

        protected:
            void OnAwake() override;

        private:
            my::observer_ptr<Game::Object::Car> m_pCar;
            my::observer_ptr<Component::SpriteRenderer> m_needleRenderer;

        private:
            void UpdateSprites();
        };
    }  // namespace Object
}  // namespace Game
