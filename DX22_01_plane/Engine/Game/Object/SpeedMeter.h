#pragma once

#include "UIObject.h"

namespace Game
{
    namespace Object
    {
        class Car;

        class SpeedMeter : public UIObject
        {
            TYPE_INFO(SpeedMeter, &UIObject::s_typeInfo);

        public:
            SpeedMeter(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;

        public:
            // --- セッター ---

            void SetTarget(my::observer_ptr<Car> car)
            {
                m_pCar = car;
            }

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
