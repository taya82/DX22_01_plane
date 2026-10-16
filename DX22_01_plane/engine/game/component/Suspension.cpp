//インクルード=================================================
#include "Suspension.h"

#include <algorithm>
#include <cmath>

#include "Rigidbody.h"
#include "Transform.h"
#include "WheelCollider.h"
#include "engine/game/object/GameObject.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>

    #include "engine/system/ui/Renderer.h"
#endif

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// セッティングを適用するコンストラクタ
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="collider">ホイールコライダーへの参照</param>
        /// <param name="settings">サスペンションの設定</param>
        /// <param name="antiRoll">アンチロールバーの設定</param>
        Suspension::Suspension(Game::Object::GameObject& owner, my::observer_ptr<WheelCollider> collider,
                               const SuspensionWheelSettings& settings,
                               const AntiRollSettings& antiRoll) :
            Component(owner),
            m_collider(collider)
        {
            ApplySettings(settings, antiRoll);
        }

        /// <summary>
        /// コンポーネントの初期化
        /// </summary>
        void Suspension::OnAwake()
        {
            if (!m_owner)
            {
                return;
            }

            m_transform = m_owner->GetTransform();
            m_rigidbody = m_owner->FindComponent<Rigidbody>();

            // 初期化時に状態をリセットする
            ResetState();

#ifdef _DEBUG
            m_debugFunctionName = "Suspension Debug##" + std::to_string(GetId());
            System::UI::RegisterPanel(m_debugFunctionName,
                                                          [this]()
                                                          {
                                                              DrawDebugUI();
                                                          });
#endif
        }

        /// <summary>
        /// コンポーネントの終了処理
        /// </summary>
        void Suspension::OnDestroy()
        {
            Deactivation();
#ifdef _DEBUG
            if (!m_debugFunctionName.empty())
            {
                System::UI::UnregisterPanel(m_debugFunctionName);
            }
            m_debugFunctionName.clear();
#endif
            m_collider.reset();
            m_rigidbody.reset();
            m_transform.reset();
            m_state = {};
            Component::OnDestroy();
        }

        /// <summary>
        /// コンポーネントが有効になったときに状態をリセットする
        /// </summary>
        void Suspension::OnEnable()
        {
            ResetState();
        }

        /// <summary>
        /// コンポーネントが無効になったときに状態をリセットする
        /// </summary>
        void Suspension::OnDisable()
        {
            ResetState();
        }

        /// <summary>
        /// 円柱の接地距離と路面に対する速度から、1輪の支持力を求める
        /// </summary>
        void Suspension::FixedUpdate()
        {
            m_state               = {};
            m_state.currentLength = m_settings.restLength;

            if (!IsReady() || !IsActiveInHierarchy() || !m_rigidbody->IsActiveInHierarchy()
                || m_rigidbody->IsKinematic())
            {
                UpdateOffset();
                return;
            }

            const auto hit = m_collider->SweepGround(m_settings.localAnchor, m_settings.restLength);
            if (hit)
            {
                // --- 接地情報の記録 ---
                m_state.grounded       = true;
                m_state.hitPosition    = hit->position;
                m_state.hitNormal      = hit->normal;
                m_state.groundActor    = hit->actor;
                m_state.groundVelocity = hit->velocity;

                // --- ストローク量の計算 ---
                // 自然長からヒット距離を引いた分だけ縮んでいるとみなし、ストローク範囲内にクランプ
                const float requiredCompression = m_settings.restLength - hit->distance;
                m_state.overtravel = (std::max)(requiredCompression - m_settings.strokeLength, 0.0f);
                m_state.compression = std::clamp(requiredCompression, 0.0f, m_settings.strokeLength);
                m_state.compressionRatio =
                    m_settings.strokeLength > 0.0f ? m_state.compression / m_settings.strokeLength : 0.0f;

                // --- 圧縮速度の計算 ---
                // 距離の飛びを微分せず、接地点における相対速度を法線方向へ投影して求める。
                // サスペンションの傾き(m_transform->GetUp()と法線のなす角)分の補正として、
                // その内積(0.1fで下限クランプ)で割ることで、浅い角度でも発散しないようにしている。
                const auto relativeVelocity = m_rigidbody->GetVelocityAtPosition(hit->position) - hit->velocity;
                const float compressionSpeed =
                    -relativeVelocity.Dot(hit->normal) / (std::max)(m_transform->GetUp().Dot(hit->normal), 0.1f);

                // --- 減衰係数の選択 ---
                // 圧縮中(compressionSpeed >= 0)は圧側、伸長中は伸側の減衰係数を使う
                const float damping = compressionSpeed >= 0.0f ? m_settings.compressionDamperCoefficient
                                                               : m_settings.reboundDamperCoefficient;

                // --- バンプストップ係数 ---
                // bumpStopStartRatioを超えた分だけ0→1へ立ち上がる、ストローク終端の急激な反力増加用の比率
                const float bump = std::clamp(
                    (m_state.compressionRatio - m_settings.bumpStopStartRatio) / (1.0f - m_settings.bumpStopStartRatio),
                    0.0f,
                    1.0f);

                // --- 支持力の計算 ---
                // ばね反力(kx) + バンプストップ反力(終端付近で急増する非線形項)
                m_state.springForce =
                    m_settings.springStiffness * m_state.compression + m_settings.bumpStopMaxForce * bump * bump;
                // ダンパー反力(圧縮/伸び速度に比例)
                m_state.damperForce = damping * compressionSpeed;

                // --- 支持力の合計 ---
                // タイヤと地面の垂直抗力は0以上(押す方向にしか働かない)
                // 異常値を防ぐために、maxForceで上限をかける
                m_state.suspensionForce =
                    std::clamp(m_state.springForce + m_state.damperForce, 0.0f, m_settings.maxForce);

                // ストローク終端を超えた分は、通常のばねとは別の硬いばねと減衰で押し戻す。
                // 伸び側では減衰で反力を弱めるが、路面を引っ張る力にはしない。
                // 通常のmaxForceとは別枠にし、短いストロークでも追加反力が失われないようにする。
                if (m_state.overtravel > 0.0f)
                {
                    constexpr float BOTTOM_OUT_STIFFNESS = 30000.0f;  // N/m
                    constexpr float BOTTOM_OUT_DAMPING   = 1500.0f;   // N s/m
                    constexpr float BOTTOM_OUT_MAX_FORCE = 20000.0f;  // N / 輪
                    m_state.bottomOutForce = std::clamp(
                        BOTTOM_OUT_STIFFNESS * m_state.overtravel + BOTTOM_OUT_DAMPING * compressionSpeed,
                        0.0f,
                        BOTTOM_OUT_MAX_FORCE);
                    m_state.suspensionForce += m_state.bottomOutForce;
                }
                m_state.totalForce = m_state.suspensionForce;

                UpdateNormalLoad();
            }

            UpdateOffset();
        }

        /// <summary>
        /// 状態リセットして、サスペンションの長さを自然長に戻す
        /// </summary>
        void Suspension::ResetState()
        {
            m_state               = {};
            m_state.currentLength = m_settings.restLength;
            UpdateOffset();

#ifdef _DEBUG
            ClearTelemetry();
#endif
        }

        /// <summary>
        /// 保存データの1アクスル分の調整値を、この1輪へ反映する。
        /// </summary>
        /// <param name="tuning">サスペンションの調整値</param>
        /// <param name="antiRoll">アンチロールバーの設定</param>
        void Suspension::ApplyTuning(const Data::SuspensionAxleTuning& tuning, const AntiRollSettings& antiRoll)
        {
            auto settings                         = m_settings;
            settings.springStiffness              = tuning.springStiffness;
            settings.strokeLength                 = tuning.strokeLength;
            settings.compressionDamperCoefficient = tuning.compressionDamping;
            settings.reboundDamperCoefficient     = tuning.reboundDamping;
            settings.bumpStopStartRatio           = tuning.bumpStopStartRatio;
            settings.bumpStopMaxForce             = tuning.bumpStopMaxForce;
            settings.maxForce                     = tuning.maxForce;

            ApplySettings(settings, antiRoll);
        }

        /// <summary>
        /// サスペンションの設定を適用する。
        /// </summary>
        /// <param name="settings">サスペンションの設定</param>
        /// <param name="antiRoll">アンチロールバーの設定</param>
        void Suspension::ApplySettings(const SuspensionWheelSettings& settings, const AntiRollSettings& antiRoll)
        {
            m_settings                              = settings;
            m_settings.restLength                   = (std::max)(m_settings.restLength, 0.0f);
            m_settings.strokeLength                 = std::clamp(m_settings.strokeLength, 0.0f, m_settings.restLength);
            m_settings.springStiffness              = (std::max)(m_settings.springStiffness, 0.0f);
            m_settings.compressionDamperCoefficient = (std::max)(m_settings.compressionDamperCoefficient, 0.0f);
            m_settings.reboundDamperCoefficient     = (std::max)(m_settings.reboundDamperCoefficient, 0.0f);
            m_settings.bumpStopStartRatio           = std::clamp(m_settings.bumpStopStartRatio, 0.0f, 0.999f);
            m_settings.bumpStopMaxForce             = (std::max)(m_settings.bumpStopMaxForce, 0.0f);
            m_settings.maxForce                     = (std::max)(m_settings.maxForce, 0.0f);
            m_antiRoll.stiffness                    = (std::max)(antiRoll.stiffness, 0.0f);
            m_antiRoll.maxForce                     = (std::max)(antiRoll.maxForce, 0.0f);

            UpdateOffset();
        }

        /// <summary>
        /// 左右の縮み差に応じて支持力を移す。両輪の最新の接地計算後に呼ぶ。
        /// </summary>
        /// <param name="other">反対のサスペンション</param>
        void Suspension::ApplyAntiRoll(Suspension& other)
        {
            // 自分自身との比較、または所有者が異なるペアは対象外
            if (&other == this || m_owner != other.m_owner)
            {
                return;
            }

            const bool bothReady             = IsReady() && other.IsReady();
            const bool bothActiveInHierarchy = IsActiveInHierarchy() && other.IsActiveInHierarchy();
            const bool bothGrounded          = m_state.grounded && other.m_state.grounded;

            // 両輪が準備完了、両輪とも有効、両輪とも接地していなければアンチロール計算を行わない
            if (!bothReady || !bothActiveInHierarchy || !bothGrounded)
            {
                return;
            }

            // 左右の圧縮差に比例してアンチロール力を発生(差が同じなら無効、片輪だけ沈むと反応)
            const float force = std::clamp(m_antiRoll.stiffness * (m_state.compression - other.m_state.compression),
                                           -(std::min)(m_antiRoll.maxForce, m_state.suspensionForce),
                                           (std::min)(m_antiRoll.maxForce, other.m_state.suspensionForce));

            // 左右の支持力を移す
            m_state.antiRollForce       = force;
            other.m_state.antiRollForce = -force;

            // アンチロール後の支持力を更新する
            m_state.totalForce       = m_state.suspensionForce + force;
            other.m_state.totalForce = other.m_state.suspensionForce - force;

            // 路面法線方向の荷重を更新する
            UpdateNormalLoad();
            other.UpdateNormalLoad();
        }

        /// <summary>
        /// サスペンションが準備完了かどうかを判定する。
        /// </summary>
        /// <returns>準備完了であればtrue、それ以外はfalse</returns>
        bool Suspension::IsReady() const
        {
            return m_transform && m_rigidbody && m_rigidbody->GetActorHandle().IsValid() && m_collider
                   && m_collider->GetOwner() == m_owner;
        }

        /// <summary>
        /// ストロークに合わせて、参照する1つのコライダーのオフセットを動かす内部関数
        /// </summary>
        void Suspension::UpdateOffset()
        {
            m_state.compression   = std::clamp(m_state.compression, 0.0f, m_settings.strokeLength);
            m_state.currentLength = m_settings.restLength - m_state.compression;
            m_state.compressionRatio =
                m_settings.strokeLength > 0.0f ? m_state.compression / m_settings.strokeLength : 0.0f;

            if (m_collider)
            {
                m_collider->SetCenterOffset(m_settings.localAnchor - DSMath::Vector3::UnitY * m_state.currentLength);
            }
        }

        /// <summary>
        /// 支持軸の力を路面法線方向の荷重へ変換する内部関数
        /// </summary>
        void Suspension::UpdateNormalLoad()
        {
            m_state.normalLoad =
                m_state.grounded ? m_state.totalForce / (std::max)(m_transform->GetUp().Dot(m_state.hitNormal), 0.1f)
                                 : 0.0f;
        }

        /// <summary>
        /// 現在のサスペンション設定から調整値を構築する内部関数
        /// </summary>
        /// <returns>サスペンションの調整値</returns>
        Data::SuspensionAxleTuning Suspension::BuildTuning() const
        {
            Data::SuspensionAxleTuning tuning;
            tuning.springStiffness    = m_settings.springStiffness;
            tuning.strokeLength       = m_settings.strokeLength;
            tuning.compressionDamping = m_settings.compressionDamperCoefficient;
            tuning.reboundDamping     = m_settings.reboundDamperCoefficient;
            tuning.bumpStopStartRatio = m_settings.bumpStopStartRatio;
            tuning.bumpStopMaxForce   = m_settings.bumpStopMaxForce;
            tuning.maxForce           = m_settings.maxForce;
            return tuning;
        }

#ifdef _DEBUG
        /// <summary>
        /// テレメトリデータを記録する。
        /// </summary>
        void Suspension::RecordTelemetry()
        {
            m_compressionHistory[m_writeIndex]   = m_state.compressionRatio;
            m_forceHistory[m_writeIndex]         = m_state.normalLoad;
            m_springForceHistory[m_writeIndex]   = m_state.springForce;
            m_damperForceHistory[m_writeIndex]   = m_state.damperForce;
            m_antiRollForceHistory[m_writeIndex] = m_state.antiRollForce;
            m_angularVelocityHistory[m_writeIndex] =
                (m_rigidbody && m_transform) ? m_rigidbody->GetAngularVelocity().Dot(m_transform->GetForward()) : 0.0f;
            m_writeIndex  = (m_writeIndex + 1) % HISTORY_SIZE;
            m_sampleCount = (std::min)(m_sampleCount + 1, HISTORY_SIZE);
        }

        /// <summary>
        /// 全グラフを現在の値で初期化する。
        /// </summary>
        void Suspension::ClearTelemetry()
        {
            m_compressionHistory.fill(m_state.compressionRatio);
            m_forceHistory.fill(m_state.normalLoad);
            m_springForceHistory.fill(m_state.springForce);
            m_damperForceHistory.fill(m_state.damperForce);
            m_antiRollForceHistory.fill(m_state.antiRollForce);
            m_angularVelocityHistory.fill(0.0f);
            m_writeIndex = m_sampleCount = 0;
        }

        /// <summary>
        /// デバッグ用のUIを描画する。
        /// </summary>
        void Suspension::DrawDebugUI()
        {
            if (ImGui::Begin("Suspension Debug"))
            {
                const auto label = GetName() + "##" + std::to_string(GetId());

                if (ImGui::CollapsingHeader(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
                {
                    ImGui::PushID(static_cast<int>(GetId()));

                    ImGui::Text("%s | Stroke %.1f%% | Load %.1f N",
                                m_state.grounded ? "Grounded" : "Air",
                                m_state.compressionRatio * 100.0f,
                                m_state.normalLoad);

                    constexpr int COUNT = HISTORY_SIZE;
                    const int offset    = static_cast<int>(m_writeIndex);

                    ImGui::PlotLines("Stroke",
                                     m_compressionHistory.data(),
                                     COUNT,
                                     offset,
                                     nullptr,
                                     0,
                                     1,
                                     ImVec2(0, 55));
                    // 底つき反力や法線方向への変換で通常の上限を超えても表示する。
                    const float loadRange = (std::max)(m_settings.maxForce + m_antiRoll.maxForce,
                                                       *std::max_element(m_forceHistory.begin(), m_forceHistory.end()));
                    ImGui::PlotLines("Load",
                                     m_forceHistory.data(),
                                     COUNT,
                                     offset,
                                     nullptr,
                                     0,
                                     (std::max)(loadRange, 1.0f),
                                     ImVec2(0, 55));

                    ImGui::Text("Spring %.1f N | Damper %.1f N | Anti-roll %.1f N",
                                m_state.springForce,
                                m_state.damperForce,
                                m_state.antiRollForce);
                    ImGui::TextDisabled("Spring includes bump stop. Components are before load conversion/clamping.");
                    ImGui::Text("Overtravel %.1f mm | Bottom-out %.1f N",
                                m_state.overtravel * 1000.0f,
                                m_state.bottomOutForce);

                    // 同じ縦軸で比較し、減衰力・アンチロール力の負方向も表示する。
                    // クランプ前の力が上限を超えても、履歴がグラフからはみ出さないようにする。
                    float forceRange = (std::max)(m_settings.maxForce + m_antiRoll.maxForce, 1.0f);
                    for (std::size_t i = 0; i < HISTORY_SIZE; ++i)
                    {
                        forceRange = (std::max)({forceRange,
                                                 std::abs(m_springForceHistory[i]),
                                                 std::abs(m_damperForceHistory[i]),
                                                 std::abs(m_antiRollForceHistory[i])});
                    }
                    ImGui::PlotLines("Spring [N]",
                                     m_springForceHistory.data(),
                                     COUNT,
                                     offset,
                                     nullptr,
                                     -forceRange,
                                     forceRange,
                                     ImVec2(0, 55));
                    ImGui::PlotLines("Damper [N]",
                                     m_damperForceHistory.data(),
                                     COUNT,
                                     offset,
                                     nullptr,
                                     -forceRange,
                                     forceRange,
                                     ImVec2(0, 55));
                    ImGui::PlotLines("Anti-roll [N]",
                                     m_antiRollForceHistory.data(),
                                     COUNT,
                                     offset,
                                     nullptr,
                                     -forceRange,
                                     forceRange,
                                     ImVec2(0, 55));
                    // 比較中に縦軸が変わらないよう、常に±1 rad/sで表示する。
                    constexpr float ROLL_RATE_RANGE = 1.0f;
                    float rollRate                  = 0.0f;
                    float peakToPeak                = 0.0f;
                    if (m_sampleCount > 0)
                    {
                        rollRate          = m_angularVelocityHistory[(m_writeIndex + HISTORY_SIZE - 1) % HISTORY_SIZE];
                        const auto bounds = std::minmax_element(m_angularVelocityHistory.begin(),
                                                                m_angularVelocityHistory.begin() + m_sampleCount);
                        peakToPeak        = *bounds.second - *bounds.first;
                    }
                    ImGui::Text("Roll Rate %.4f rad/s | History peak-to-peak %.4f rad/s", rollRate, peakToPeak);
                    ImGui::TextDisabled("Fixed scale: -1 to +1 rad/s");
                    ImGui::PlotLines("Roll Rate [rad/s]",
                                     m_angularVelocityHistory.data(),
                                     COUNT,
                                     offset,
                                     nullptr,
                                     -ROLL_RATE_RANGE,
                                     ROLL_RATE_RANGE,
                                     ImVec2(0, 55));

                    if (ImGui::Button("Clear Graphs"))
                    {
                        ClearTelemetry();
                    }

                    ImGui::PopID();
                }
            }

            ImGui::End();
        }
#endif
    }  // namespace Component
}  // namespace Game
