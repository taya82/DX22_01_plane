#pragma once

#include <optional>

#include "Component.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/RecoveryPoint.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;

        /// <summary>
        /// 走行中の横転、場外落下、長押しを調べ、復帰のタイミングをシーンに通知する
        /// </summary>
        class CarRecovery : public Component
        {
            TYPE_INFO(CarRecovery, &Component::s_typeInfo);

        public:
            CarRecovery(Game::Object::GameObject& owner, float wallDistance, float minHeight);

            [[nodiscard]] bool UpdateRecovery(float dt);
            [[nodiscard]] std::optional<Data::RecoveryPoint> FindGroundPoint(const Common::Math::Vector3& position, float yaw) const;

        public:
            // --- ゲッター ---

            [[nodiscard]] float GetHoldProgress() const;
            [[nodiscard]] float GetAutoRecoverySeconds() const;

        protected:
            void OnAwake() override;

        private:
            my::observer_ptr<Rigidbody> m_pRigidbody;
            float m_wallDistance;
            float m_minHeight;
            float m_overturnedTime = 0.0f;
            float m_holdTime       = 0.0f;
            float m_cooldown       = 0.0f;
            bool m_waitForRelease  = false;
        };
    }  // namespace Component
}  // namespace Game
