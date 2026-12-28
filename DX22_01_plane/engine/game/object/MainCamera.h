#pragma once

#include <SimpleMath.h>
#include <string>
#include <string_view>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/CameraSettings.h"
#include "GameObject.h"

namespace Game
{
    namespace Component
    {
        class PerspectiveCamera;
        class Rigidbody;
        class Transform;
    }  // namespace Component

    namespace Object
    {
        class Car;

        /// <summary>
        /// メインカメラ
        /// </summary>
        class MainCamera : public GameObject
        {
            TYPE_INFO(MainCamera, &GameObject::s_typeInfo);

        public:
            MainCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void LateUpdate() override;

        public:
            // --- セッター ---

            void SetTarget(my::observer_ptr<Component::Transform> target);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        protected:
            // --- ゲッター ---

            [[nodiscard]] virtual bool IsManualViewEnabled() const
            {
                return true;
            }

            [[nodiscard]] my::observer_ptr<Component::Transform> GetFollowTarget() const
            {
                return m_targetTransform;
            }

            [[nodiscard]] my::observer_ptr<Component::PerspectiveCamera> GetPerspectiveCamera() const
            {
                return m_camera;
            }

        private:
            Data::CameraSettings m_settings;
            std::string m_settingsMessage;

            my::observer_ptr<Component::PerspectiveCamera> m_camera;
            my::observer_ptr<Component::Transform> m_targetTransform;
            my::observer_ptr<Component::Rigidbody> m_targetRigidbody;  // SetTargetで取得する追従対象の剛体
            my::observer_ptr<Car> m_targetCar;

            // 追従対象と水平移動の履歴
            bool m_followInitialized;
            DirectX::SimpleMath::Vector3 m_previousTargetPosition;
            float m_forwardSpeed;
            float m_groundSpeedKmh;   // 視野角に使う平滑化した水平速度 [km/h]
            float m_groundSpeedRate;  // 発進時の揺れに使う水平速度の変化率 [(km/h)/s]
            float m_followDirection;
            float m_directionVelocity;
            float m_cruiseForwardSpeed;  // 発進時の遅れを計算するための前進速度 [m/s]
            float m_followDistance;      // 加速による開きも含めた描画時の水平距離
            float m_distanceVelocity;

            // 停車判定
            DirectX::SimpleMath::Vector3 m_stationaryOrigin;  // 停車判定区間の開始位置
            float m_stationaryTime;                           // 停車候補の経過時間 [s]

            // 注視点の先読みと旋回時の横ずれ
            DirectX::SimpleMath::Vector3 m_smoothedLookAt;
            float m_lookAhead;
            float m_lookAheadVelocity;
            float m_previousTargetDirection;
            float m_turnRate;
            float m_turnLookOffset;
            float m_turnLookVelocity;

            // カメラ位置と注視点で共通の縦勾配と基準高さを使う。
            float m_followSlope;  // 車の前方が上を向くときに正となる追従角 [rad]
            float m_followHeight;
            float m_verticalSpeed;           // 微振動を抑えた車体の上下速度 [m/s]
            float m_verticalSpringOffset;    // 車体を基準としたばねの変位 [m]
            float m_verticalSpringVelocity;  // ばねのワールド上下速度 [m/s]

            // 低速からの発進時に加える揺れ
            float m_launchShakeTime;
            float m_launchShakeStrength;
            bool m_wasDrivingForward;

            // 通常の追従状態とは独立した右スティックの視点補正。
            float m_manualYaw;
            float m_manualElevation;
            float m_manualBlend;
            float m_previousStickYaw;
            float m_manualTargetYaw;  // 入力の回転を連続した角度として保持する
            bool m_stickActive;

#ifdef _DEBUG
            std::string m_uiPanelName;
            bool m_settingsDirty;
            Data::CameraSettings m_settingsBaseline;
            int m_settingsGroup;
            bool m_settingsFineAdjust;
            bool m_settingsOnlyChanged;
            bool m_settingsUseSlider;
#endif

        private:
            void UpdateFollowCamera(float dt);
            void ResetFollowCamera(const DirectX::SimpleMath::Vector3& targetPos, float direction);
            DirectX::SimpleMath::Vector3 GetFollowVelocity(const DirectX::SimpleMath::Vector3& displacement, float dt);
            void UpdateFollowState(const DirectX::SimpleMath::Vector3& targetPos,
                                   const DirectX::SimpleMath::Vector3& velocity,
                                   float direction, float dt);
            void UpdateTurnLook(float direction, float dt);
            void UpdateFollowDistance(const DirectX::SimpleMath::Vector3& targetPos, float dt);
            void UpdateFollowHeight(float targetHeight, float verticalSpeed, float dt);
            DirectX::SimpleMath::Vector3 UpdateLaunchShake(float dt);
            void UpdateManualView(float dt);
            void UpdateCameraPosition(const DirectX::SimpleMath::Vector3& targetPos);
            void UpdateLookAt(const DirectX::SimpleMath::Vector3& targetPos, float dt);
            DirectX::SimpleMath::Vector3 GetSlopeOffset(float right, float up, float forward) const;

#ifdef _DEBUG
            void DrawSettingsImGui();
#endif
        };
    }  // namespace Object
}  // namespace Game
