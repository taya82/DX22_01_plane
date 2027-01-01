#pragma once
#include <SimpleMath.h>
#include <my/observer_ptr.h>
#include <span>
#include <string>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class Suspension;
        class Transform;
        class WheelCollider;

        /// <summary>
        /// 車輪の物理特性を定義する構造体
        /// </summary>
        struct WheelSettings
        {
            DirectX::SimpleMath::Vector3 mountPosition = DirectX::SimpleMath::Vector3::Zero;  // 車体のローカル座標でのサスペンション取付位置
            float tireInertia                          = 3.24f;                               // 回転慣性 [kg m^2]。車体質量には加算しない
            float longitudinalStiffness                = 1800.0f;                             // 前後の滑りに対する摩擦力 [N s/m]
            float lateralStiffness                     = 1800.0f;                             // 横滑りに対する摩擦力 [N s/m]
            float lateralCorrection                    = 1.0f;                                // 横速度の補正量 [0, 1]。0=補正なし、1=全除去
        };

        /// <summary>
        /// 車輪の状態を保持する構造体
        /// </summary>
        struct WheelState
        {
            float angularVelocity   = 0.0f;
            float rotationAngle     = 0.0f;
            float longitudinalSlip  = 0.0f;
            float longitudinalForce = 0.0f;
            float lateralForce      = 0.0f;
            float lateralGripScale  = 1.0f;  // 旋回時の横グリップ倍率
        };

        /// <summary>
        /// 1輪の支持力の適用と、回転・滑り・摩擦・反作用トルクを担当するコンポーネント
        /// </summary>
        class Wheel : public Component
        {
            TYPE_INFO(Wheel, &Component::s_typeInfo);

        public:
            Wheel(Game::Object::GameObject& owner, std::string_view wheelName, bool isFront, const WheelSettings& settings);

            // 全輪の接地・アンチロール確定後に車体につき1回呼ぶ。
            // 横速度を1回補正してから、同じ車体に属する全Wheelの力と回転を更新する。
            static void SimulateVehicle(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime, float assistAcceleration = 0.0f);

            void ApplySettings(const WheelSettings& settings);

            void ResetState();

            void ResetCommands();

            [[nodiscard]] bool IsReady() const;

        public:
            // --- ゲッター ---

            [[nodiscard]] const WheelState& GetState() const;

            [[nodiscard]] const WheelSettings& GetSettings() const;

            [[nodiscard]] my::observer_ptr<Suspension> GetSuspension() const;

            [[nodiscard]] my::observer_ptr<WheelCollider> GetCollider() const;

            // --- セッター ---

            void SetDriveForces(float driveForce, float brakeForce, float maxSpeed);

            void SetSteeringAngle(float radians);

            // 前後方向の剛性 [N s/m]。0で前後の摩擦なし。
            void SetLongitudinalStiffness(float stiffness);

            // 横剛性 [N s/m]。0で横摩擦なし。速度補正量とは独立した設定。
            void SetLateralStiffness(float stiffness);

            // 開発用の補正量 [0, 1]。中間値は60Hzで1ステップに除去する横速度の割合。
            void SetLateralCorrection(float amount);

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            my::observer_ptr<Suspension> m_suspension;
            my::observer_ptr<Rigidbody> m_rigidbody;
            my::observer_ptr<Transform> m_transform;

            WheelSettings m_settings;
            WheelState m_state;

            float m_driveForce;
            float m_brakeForce;
            float m_maxSpeed;
            float m_steeringAngle;
            bool m_wasBrakingOnGround;
            float m_brakeGripScale;  // 制動開始時の前輪の横力上限倍率

            const bool m_isFront;

        private:
            void Simulate(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime, float assistForce);
            void ApplyVehicleLateralCorrection(std::span<const my::observer_ptr<Wheel>> wheels, float deltaTime);

            bool TryGetFrictionDirections(DirectX::SimpleMath::Vector3& forward, DirectX::SimpleMath::Vector3& right) const;
            DirectX::SimpleMath::Vector2 CalculateFrictionResponseBounds(std::span<const my::observer_ptr<Wheel>> wheels,
                                                                         const DirectX::SimpleMath::Vector3& forward,
                                                                         const DirectX::SimpleMath::Vector3& right) const;

            [[nodiscard]] float CalculateLaunchGripScale(float assistForce, float frictionLimit) const;
            [[nodiscard]] float CalculateRearGripScale(std::span<const my::observer_ptr<Wheel>> wheels) const;

        public:
            void ApplyContactForce(const DirectX::SimpleMath::Vector3& force);
            void ApplyTireFriction(std::span<const my::observer_ptr<Wheel>> wheels,
                                   float deltaTime,
                                   float& angularVelocity,
                                   float assistForce = 0.0f);

            float CalculateInputRotation(float deltaTime, float assistForce = 0.0f) const;

#ifdef _DEBUG
            std::string m_debugFunctionName;
            void DrawDebugUI();
#endif
        };
    }  // namespace Component
}  // namespace Game
