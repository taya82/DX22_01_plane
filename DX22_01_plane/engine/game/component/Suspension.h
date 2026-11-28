#pragma once

#include <SimpleMath.h>
#include <array>
#include <my/observer_ptr.h>
#include <optional>
#include <string>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/SuspensionTuningProfile.h"
#include "engine/system/physics/PhysicsActorHandle.h"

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
            float springStiffness                    = 1200.0f;                             // スプリングの剛性（バネ定数）
            float strokeLength                       = 0.55f;                               // 最大圧縮ストローク
            float compressionDamperCoefficient       = 140.0f;                              // 縮み側のダンパー係数
            float reboundDamperCoefficient           = 220.0f;                              // 伸び側のダンパー係数
            float bumpStopMaxForce                   = 3000.0f;                             // 完全圧縮時の追加支持力
            float maxForce                           = 5000.0f;                             // ばね・ダンパー力の上限
        };

        /// <summary>
        /// 同じ車軸の左右で共有するアンチロール設定
        /// </summary>
        struct AntiRollSettings
        {
            float stiffness = 500.0f;
            float maxForce  = 1000.0f;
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
                       const SuspensionWheelSettings& settings,
                       const AntiRollSettings& antiRoll);

            void FixedUpdate() override;

            void ResetState();

            void ApplyTuning(const Data::SuspensionAxleTuning& tuning, const AntiRollSettings& antiRoll);
            void ApplySettings(const SuspensionWheelSettings& settings, const AntiRollSettings& antiRoll);
            void ApplyAntiRoll(Suspension& other);

            [[nodiscard]] bool IsReady() const;

            [[nodiscard]] std::optional<DirectX::SimpleMath::Vector3> FindTreadContactCentre(const System::Physics::PhysicsActorHandle& ground) const;

        public:
            // --- ゲッター ---

            [[nodiscard]] Data::SuspensionAxleTuning GetTuning() const
            {
                return BuildTuning();
            }

            [[nodiscard]] const SuspensionWheelSettings& GetSettings() const
            {
                return m_settings;
            }

            [[nodiscard]] const AntiRollSettings& GetAntiRollSettings() const
            {
                return m_antiRoll;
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
            AntiRollSettings m_antiRoll;
            SuspensionWheelState m_state;

        private:
            void UpdateOffset();
            void UpdateNormalLoad();

            [[nodiscard]] Data::SuspensionAxleTuning BuildTuning() const;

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
