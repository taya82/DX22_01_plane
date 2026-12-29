#pragma once

#include <SimpleMath.h>
#include <array>
#include <my/observer_ptr.h>
#include <optional>
#include <string>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/SuspensionTuningProfile.h"
#include "Engine/System/Physics/PhysicsActorHandle.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class Transform;
        class WheelCollider;

        /// <summary>
        /// サスペンションの設定
        /// </summary>
        struct SuspensionWheelSettings
        {
            DirectX::SimpleMath::Vector3 localAnchor = DirectX::SimpleMath::Vector3::Zero;  // サスペンションの取り付け位置（ローカル座標）
            float restLength                         = 0.9f;                                // サスペンションの自然長（最大ストロークを収容する）
            Data::SuspensionAxleTuning tuning;                                              // 車軸ごとのばね・ダンパー設定
        };

        /// <summary>
        /// サスペンションの状態
        /// </summary>
        struct SuspensionWheelState
        {
            System::Physics::PhysicsActorHandle groundActor;                                   // 同じ物理ステップ内で力を返す路面
            DirectX::SimpleMath::Vector3 groundVelocity = DirectX::SimpleMath::Vector3::Zero;  // 同じ物理ステップ内で力を返す路面の速度
            bool grounded                               = false;                               // 地面に接地しているかどうか
            bool wasGrounded                            = false;                               // 前回の固定更新で接地していたか（状態リセットで解除）
            float currentLength                         = 0.0f;                                // 現在のサスペンションの長さ
            float compression                           = 0.0f;                                // サスペンションの圧縮量
            float compressionRatio                      = 0.0f;                                // ストロークに対する圧縮率（0～1）
            float overtravel                            = 0.0f;                                // ストローク上限を超えた圧縮量 [m]
            float bottomOutForce                        = 0.0f;                                // 底つき時の追加支持力 [N]
            float springForce                           = 0.0f;                                // バンプストップを含むばね力
            float damperForce                           = 0.0f;                                // 縮み・伸び方向を含むダンパー力
            float suspensionForce                       = 0.0f;                                // 底つき反力を含む支持力（0以上）
            float antiRollForce                         = 0.0f;                                // アンチロールバーが加えた符号付きの力
            float normalLoad                            = 0.0f;                                // 路面法線方向の支持荷重（摩擦力の上限に使う）
            float totalForce                            = 0.0f;                                // アンチロールを含む支持軸方向の力（0以上）
            DirectX::SimpleMath::Vector3 hitPosition    = DirectX::SimpleMath::Vector3::Zero;  // 接地している場合のヒット位置
            DirectX::SimpleMath::Vector3 hitNormal      = DirectX::SimpleMath::Vector3::Up;    // 接地している場合のヒット法線
        };

        /// <summary>
        /// 1輪の接地・ばね・減衰・アンチロールを計算するコンポーネント
        /// </summary>
        class Suspension : public Component
        {
            TYPE_INFO(Suspension, &Component::s_typeInfo);

        public:
            Suspension(Game::Object::GameObject& owner,
                       my::observer_ptr<WheelCollider> collider,
                       const DirectX::SimpleMath::Vector3& localAnchor,
                       bool isFront);

            void FixedUpdate() override;

            void ResetState();

            void ApplyTuning(const Data::SuspensionAxleTuning& tuning);
            void SetLocalAnchor(const DirectX::SimpleMath::Vector3& localAnchor);
            void ApplyAntiRoll(Suspension& other);

            [[nodiscard]] bool IsReady() const;

            [[nodiscard]] std::optional<DirectX::SimpleMath::Vector3> FindTreadContactCentre(const System::Physics::PhysicsActorHandle& ground) const;

        public:
            // --- ゲッター ---

            [[nodiscard]] const Data::SuspensionAxleTuning& GetTuning() const
            {
                return m_settings.tuning;
            }

            [[nodiscard]] const SuspensionWheelSettings& GetSettings() const
            {
                return m_settings;
            }

            [[nodiscard]] const SuspensionWheelState& GetState() const
            {
                return m_state;
            }

            [[nodiscard]] my::observer_ptr<WheelCollider> GetCollider() const
            {
                return m_collider;
            }

#ifdef _DEBUG
            // アンチロール後、固定更新ごとにCarから呼ぶ。
            void RecordTelemetry();
#endif

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            my::observer_ptr<WheelCollider> m_collider;
            my::observer_ptr<Rigidbody> m_rigidbody;
            my::observer_ptr<Transform> m_transform;

            SuspensionWheelSettings m_settings;
            const float m_antiRollStiffness;
            SuspensionWheelState m_state;

        private:
            void UpdateOffset();
            void UpdateNormalLoad();

#ifdef _DEBUG
            static constexpr std::size_t HISTORY_SIZE                = 300;
            std::array<float, HISTORY_SIZE> m_compressionHistory     = {};
            std::array<float, HISTORY_SIZE> m_forceHistory           = {};
            std::array<float, HISTORY_SIZE> m_springForceHistory     = {};
            std::array<float, HISTORY_SIZE> m_damperForceHistory     = {};
            std::array<float, HISTORY_SIZE> m_antiRollForceHistory   = {};
            std::array<float, HISTORY_SIZE> m_angularVelocityHistory = {};
            std::size_t m_writeIndex                                 = 0;
            std::size_t m_sampleCount                                = 0;
            std::string m_debugFunctionName;
            void ClearTelemetry();
            void DrawDebugUI();
#endif
        };
    }  // namespace Component
}  // namespace Game
