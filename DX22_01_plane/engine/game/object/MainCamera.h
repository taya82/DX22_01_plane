#pragma once

#include <SimpleMath.h>
#include <string>
#include <string_view>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/CameraSettings.h"

namespace Game
{
    namespace Component
    {
        class PerspectiveCamera;
        class Transform;
    }  // namespace Component

    namespace Object
    {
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

            void SetTarget(my::observer_ptr<Component::Transform> target)
            {
                m_targetTransform   = target;
                m_followInitialized = false;
            }

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            Data::CameraSettings m_settings;
            std::string m_settingsMessage;

            my::observer_ptr<Component::PerspectiveCamera> m_camera;
            my::observer_ptr<Component::Transform> m_targetTransform;

            // 追従用の履歴。ターゲット変更・リスポーン時に初期化する。
            DirectX::SimpleMath::Vector3 m_previousTargetPosition;
            DirectX::SimpleMath::Vector3 m_smoothedLookAt;
            float m_followDirection;
            float m_forwardSpeed;
            float m_lagFollowSpeed;           // 加速時に車の速度を遅れて追う速度
            float m_directionVelocity;        // 回り込みの角速度
            float m_followDistance;           // 現在の水平距離
            float m_distanceVelocity;         // 水平距離の変化速度
            float m_lookAhead;                // 現在の先読み距離
            float m_lookAheadVelocity;        // 先読み距離の変化速度
            float m_previousTargetDirection;  // 旋回角速度の推定に使う前回の車体の向き
            float m_turnRate;                 // 平滑化した旋回角速度
            float m_turnLookOffset;           // 旋回側へ寄せる注視点の横ずれ量
            float m_turnLookVelocity;         // 横ずれ量の変化速度
            bool m_followInitialized;

            // カメラ位置と注視点で共通の高さを使い、上下追従のずれによる仰角変化を防ぐ。
            float m_followHeight;
            float m_verticalSpringHeight;    // 上下ばねの内部位置（出力制限前）
            float m_verticalSpringVelocity;  // 上下ばねの変化速度

            // 通常の追従状態とは独立した右スティックの視点補正。
            float m_manualYaw;
            float m_manualElevation;
            float m_manualBlend;
            float m_previousStickYaw;
            float m_manualTargetYaw;  // 入力の回転を連続した角度として保持する
            bool m_stickActive;

        private:
            void UpdateFollowCamera(float dt);
            void ResetFollowCamera(const DirectX::SimpleMath::Vector3& targetPos, float direction);
            void UpdateFollowState(const DirectX::SimpleMath::Vector3& targetPos, float direction, float dt);
            void UpdateTurnLook(float direction, float dt);
            void UpdateFollowDistance(float dt);
            void UpdateFollowHeight(float targetHeight, float dt);
            void UpdateManualView(float dt);
            void UpdateCameraPosition(const DirectX::SimpleMath::Vector3& targetPos);
            void UpdateLookAt(const DirectX::SimpleMath::Vector3& targetPos, float dt);

        private:
#ifdef _DEBUG
            std::string m_uiPanelName;
            bool m_settingsDirty;
            Data::CameraSettings m_settingsBaseline;
            int m_settingsGroup;
            bool m_settingsFineAdjust;
            bool m_settingsOnlyChanged;
            bool m_settingsUseSlider;
            void DrawSettingsImGui();
#endif
        };
    }  // namespace Object
}  // namespace Game
