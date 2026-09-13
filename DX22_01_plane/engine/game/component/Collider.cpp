//インクルード=================================================
#include "Collider.h"

#include <PxPhysicsAPI.h>
#include <algorithm>
#include <cmath>
#include <extensions/PxCustomGeometryExt.h>
#include <external/ImGui/imgui.h>
#include <geometry/PxCustomGeometry.h>
#include <mutex>
#include <unordered_set>

#include "Camera.h"
#include "Rigidbody.h"
#include "Transform.h"
#include "engine/game/object/DefaultCamera.h"
#include "engine/game/object/GameObject.h"
#include "engine/game/object/MainCamera.h"
#include "engine/system/debug/DebugPrimitive.h"
#include "engine/system/debug/DebugUI.h"

//API
#include "engine/api/PhysicsManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr const char* COLLIDER_DEBUG_FUNCTION_NAME = "Collider Debug";

            std::unordered_set<my::observer_ptr<Game::Component::Collider>> g_colliders;
            std::mutex g_collidersMutex;
            bool g_isColliderDebugDrawEnabled = false;
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Collider::Collider(Type type) :
            m_type(type),
            m_isTrigger(false)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とマテリアルの生成
        /// </summary>
        void Collider::Initialize()
        {
            if (!m_owner)
            {
                return;
            }

            m_pTransform = m_owner->GetTransform();
            m_pRigidbody = m_owner->FindComponent<Rigidbody>();
            if (!m_pRigidbody)
            {
                // Rigidbodyがアタッチされていなかったら強制的にアタッチする
                m_pRigidbody = m_owner->AddComponent<Rigidbody>();
            }

            // マテリアルの作成
            auto physics = API::Physics().GetPhysics();
            m_pMaterial.reset(physics ? physics->createMaterial(0.5f, 0.5f, 0.5f) : nullptr);

#ifdef _DEBUG
            RegisterDebugDraw();
#endif
        }

        /// <summary>
        /// シェイプとマテリアルの後片付けの後片付け
        /// </summary>
        void Collider::Finalize()
        {
            ClearContacts();
#ifdef _DEBUG
            UnregisterDebugDraw();
#endif

            // アクター（剛体）からShapeを取り外す
            if (m_pShape)
            {
                m_pShape->userData = nullptr;

                if (physx::PxRigidActor* actor = m_pShape->getActor())
                {
                    actor->detachShape(*m_pShape);
                }

               m_pShape.reset();
            }

            m_pMaterial.reset();
        }

        /// <summary>
        /// コライダーが有効化されたときの処理
        /// </summary>
        void Collider::OnEnable()
        {
            if (m_pShape)
            {
                SetTrigger(m_isTrigger);
                m_pShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, true);
            }
        }

        /// <summary>
        /// コライダーが無効化されたときの処理
        /// </summary>
        void Collider::OnDisable()
        {
            ClearContacts();
            if (m_pShape)
            {
                // 物理演算（衝突判定）から除外
                m_pShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
                m_pShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, false);
                // レイキャスト（Raycast）などのシーンクエリから除外
                m_pShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, false);
            }
        }

        /// <summary>
        /// 条件を満たす接触点の中から、法線が指定した上方向に最も向いているものを探す
        /// </summary>
        /// <param name="up">上方向を表す単位ベクトル</param>
        /// <param name="minNormalDot">接触法線と上方向の内積のしきい値。この値を超える接触点を候補とする</param>
        /// <returns>選ばれた接触点。非アクティブ、トリガー、または候補がない場合は std::nullopt</returns>
        std::optional<System::Physics::ContactPoint> Collider::FindSupportContact(
            const DirectX::SimpleMath::Vector3& up,
            float minNormalDot) const
        {
            std::optional<System::Physics::ContactPoint> result;
            if (!IsActiveInHierarchy() || IsTrigger())
            {
                return result;
            }
            float bestDot = minNormalDot;
            for (const auto& [id, contacts] : m_contacts)
            {
                for (const auto& contact : contacts)
                {
                    const float dot = contact.normal.Dot(up);
                    if (dot > bestDot)
                    {
                        bestDot = dot;
                        result  = contact;
                    }
                }
            }
            return result;
        }

        /// <summary>
        /// コライダーの種類を取得する
        /// </summary>
        /// <returns>コライダーの種類</returns>
        Collider::Type Collider::GetType() const
        {
            return m_type;
        }

        /// <summary>
        /// 静止摩擦係数を取得する
        /// </summary>
        /// <returns>静止摩擦係数</returns>
        float Collider::GetStaticfriction() const
        {
            return m_pMaterial ? m_pMaterial->getStaticFriction() : 0.0f;
        }

        /// <summary>
        /// 動摩擦係数を取得する
        /// </summary>
        /// <returns>動摩擦係数</returns>
        float Collider::GetDynamicfriction() const
        {
            return m_pMaterial ? m_pMaterial->getDynamicFriction() : 0.0f;
        }

        /// <summary>
        /// 反発係数を取得する
        /// </summary>
        /// <returns>反発係数</returns>
        float Collider::GetRestitution() const
        {
            return m_pMaterial ? m_pMaterial->getRestitution() : 0.0f;
        }

        /// <summary>
        /// コライダーの中心オフセットを取得する
        /// </summary>
        /// <returns>コライダーの中心オフセット</returns>
        DirectX::SimpleMath::Vector3 Collider::GetCenterOffset() const
        {
            const auto position = m_pShape ? m_pShape->getLocalPose().p : physx::PxVec3(0.0f);
            return {position.x, position.y, position.z};
        }

        /// <summary>
        /// 静止摩擦係数を設定する
        /// </summary>
        /// <param name="friction">静止摩擦係数</param>
        void Collider::SetStaticFriction(float friction)
        {
            if (m_pMaterial)
            {
                float f = std::clamp(friction, 0.0f, 1.0f);
                m_pMaterial->setStaticFriction(f);
            }
        }

        /// <summary>
        /// 動摩擦係数を設定する
        /// </summary>
        /// <param name="friction">動摩擦係数</param>
        void Collider::SetDynamicFriction(float friction)
        {
            if (m_pMaterial)
            {
                float f = std::clamp(friction, 0.0f, 1.0f);
                m_pMaterial->setDynamicFriction(f);
            }
        }

        /// <summary>
        /// 反発係数を設定する
        /// </summary>
        /// <param name="restitution">反発係数</param>
        void Collider::SetRestitution(float restitution)
        {
            if (m_pMaterial)
            {
                m_pMaterial->setRestitution(std::max(restitution, 0.0f));
            }
        }

        /// <summary>
        /// トリガーモードを設定する
        /// </summary>
        /// <param name="isTrigger">トリガーモードにするかどうか</param>
        void Collider::SetTrigger(bool isTrigger)
        {
            if (m_isTrigger != isTrigger)
            {
                ClearContacts();
            }
            m_isTrigger = isTrigger;

            if (m_pShape)
            {
                // 先に現在の種類を解除し、TriggerとSimulationが同時に有効になるのを防ぐ。
                m_pShape->setFlag(
                    isTrigger ? physx::PxShapeFlag::eSIMULATION_SHAPE : physx::PxShapeFlag::eTRIGGER_SHAPE,
                    false);
                m_pShape->setFlag(
                    isTrigger ? physx::PxShapeFlag::eTRIGGER_SHAPE : physx::PxShapeFlag::eSIMULATION_SHAPE,
                    true);
            }
        }

        /// <summary>
        /// コライダーの中心オフセットを設定する
        /// </summary>
        /// <param name="offset">コライダーの中心オフセット</param>
        void Collider::SetCenterOffset(const DirectX::SimpleMath::Vector3& offset)
        {
            if (m_pShape)
            {
                auto localPose = m_pShape->getLocalPose();
                localPose.p    = physx::PxVec3(offset.x, offset.y, offset.z);
                m_pShape->setLocalPose(localPose);
            }
        }

        /// <summary>
        /// 衝突開始の通知を受け取り、登録された衝突コールバックを呼び出す内部関数
        /// </summary>
        /// <param name="other">衝突した相手の通知受信先（Colliderまたはその派生クラス）</param>
        void Collider::OnCollisionEnter(System::Physics::IPhysicsEventReceiver& other)
        {
            if (onCollisionEnter)
            {
                onCollisionEnter(my::observer_ptr<Collider>(static_cast<Collider*>(&other)));
            }
        }

        /// <summary>
        /// トリガー接触開始の通知を受け取り、登録されたトリガーコールバックを呼び出す内部関数
        /// </summary>
        /// <param name="other">トリガー接触した相手の通知受信先（Colliderまたはその派生クラス）</param>
        void Collider::OnTriggerEnter(System::Physics::IPhysicsEventReceiver& other)
        {
            if (onTriggerEnter)
            {
                onTriggerEnter(my::observer_ptr<Collider>(static_cast<Collider*>(&other)));
            }
        }

        /// <summary>
        /// 生成済みの m_pShape を Rigidbody のアクターにアタッチし、
        /// 形状が増えたことに伴う質量・慣性の再計算をRigidbodyに依頼する内部関数
        /// </summary>
        /// <returns>アタッチに成功したかどうか</returns>
        bool Collider::AttachShape()
        {
            if (!m_pRigidbody || !m_pShape)
            {
                return false;
            }

            // 接触イベントの通知先を登録
            m_pShape->userData = static_cast<System::Physics::IPhysicsEventReceiver*>(this);

            if (!m_pRigidbody->AttachShape(*m_pShape))
            {
                return false;
            }

            return true;
        }

        /// <summary>
        /// 寸法を検証し、変更がある場合だけ更新する内部関数
        /// </summary>
        /// <param name="current">更新対象の寸法</param>
        /// <param name="value">指定された寸法</param>
        /// <returns>寸法を変更した場合はtrue</returns>
        bool Collider::TryUpdateDimension(float& current, float value)
        {
            if (!std::isfinite(value) || value <= 0.0f)
            {
                return false;
            }

            constexpr float MIN_DIMENSION = 0.001f;
            const float newValue          = (std::max)(value, MIN_DIMENSION);

            if (current == newValue)
            {
                return false;
            }

            current = newValue;
            return true;
        }

        /// <summary>
        /// 寸法を検証し、変更がある場合だけ更新する内部関数
        /// </summary>
        /// <param name="current">更新対象の寸法</param>
        /// <param name="value">指定された寸法</param>
        /// <returns>寸法を変更した場合はtrue</returns>
        bool Collider::TryUpdateDimension(DSMath::Vector3& current, const DSMath::Vector3& value)
        {
            // 不正な成分があれば、どの軸も変更しない。
            if (!std::isfinite(value.x) || value.x <= 0.0f || !std::isfinite(value.y) || value.y <= 0.0f
                || !std::isfinite(value.z) || value.z <= 0.0f)
            {
                return false;
            }

            DSMath::Vector3 newValue = current;

            // float版を使い、最小値の適用と変更判定を各軸で行う。
            const bool changedX = TryUpdateDimension(newValue.x, value.x);
            const bool changedY = TryUpdateDimension(newValue.y, value.y);
            const bool changedZ = TryUpdateDimension(newValue.z, value.z);

            if (!changedX && !changedY && !changedZ)
            {
                return false;
            }

            current = newValue;
            return true;
        }

        /// <summary>
        /// 接触情報の更新を受け取る内部関数
        /// </summary>
        /// <param name="contactId">接触の識別子</param>
        /// <param name="contacts">接触点の配列</param>
        void Collider::OnContactUpdate(std::uintptr_t contactId,
                                       std::span<const System::Physics::ContactPoint> contacts)
        {
            m_contacts[contactId].assign(contacts.begin(), contacts.end());
        }

        /// <summary>
        /// 接触情報の喪失を受け取る内部関数
        /// </summary>
        /// <param name="contactId">接触の識別子</param>
        void Collider::OnContactLost(std::uintptr_t contactId)
        {
            m_contacts.erase(contactId);
        }

#ifdef _DEBUG
        /// <summary>
        /// 生存中Colliderの集合に自身を登録する。
        /// 最初のCollider登録時だけDebugUIへ関数を登録する。
        /// </summary>
        void Collider::RegisterDebugDraw()
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            const bool inserted = g_colliders.emplace(this).second;
            if (inserted && g_colliders.size() == 1)
            {
                System::Debug::DebugUI::RegisterDebugFunction(COLLIDER_DEBUG_FUNCTION_NAME,
                                                              []()
                                                              {
                                                                  DebugDrawMenu();
                                                              });
            }
        }

        /// <summary>
        /// 生存中Colliderの集合から自身を解除する。
        /// 最後のCollider解除時にDebugUIの登録も解除する。
        /// </summary>
        void Collider::UnregisterDebugDraw()
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            if (g_colliders.erase(this) > 0 && g_colliders.empty())
            {
                System::Debug::DebugUI::UnregisterDebugFunction(COLLIDER_DEBUG_FUNCTION_NAME);
            }
        }

        /// <summary>
        /// ImGuiで全Collider共通の描画スイッチを表示する。
        /// </summary>
        void Collider::DebugDrawMenu()
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            ImGui::Begin("Collider Debug");
            ImGui::Checkbox("Draw All Colliders", &g_isColliderDebugDrawEnabled);
            ImGui::Text("Collider Count: %zu", g_colliders.size());
            ImGui::End();

            if (!g_isColliderDebugDrawEnabled)
            {
                return;
            }

            auto cam = Object::GameObject::FindByName<Object::MainCamera>("MainCamera");
            if (cam)
            {
                auto camera = cam->FindComponent<Camera>();
                if (camera)
                {
                    camera->Adapt();
                }
            }

            for (const my::observer_ptr<Collider> collider : g_colliders)
            {
                if (collider)
                {
                    collider->DebugDraw();
                }
            }
        }

        /// <summary>
        /// Colliderの種類に応じて、PhysXが保持する寸法と姿勢でワイヤーを描画する。
        /// </summary>
        void Collider::DebugDraw() const
        {
            if (!m_pShape)
            {
                return;
            }

            const physx::PxRigidActor* actor = m_pShape->getActor();
            if (!actor)
            {
                return;
            }

            const physx::PxTransform pxPose = actor->getGlobalPose() * m_pShape->getLocalPose();
            const DSMath::Vector3 position(pxPose.p.x, pxPose.p.y, pxPose.p.z);
            const DSMath::Quaternion rotation(pxPose.q.x, pxPose.q.y, pxPose.q.z, pxPose.q.w);
            const physx::PxGeometryHolder geometry = m_pShape->getGeometry();

            DSMath::Vector3 scale;
            // 描画する種類は自前のTypeで選ぶ。
            // PhysXの種類は、対応するジオメトリを安全に取得するために確認する。
            switch (m_type)
            {
                case Type::Box:
                {
                    if (geometry.getType() != physx::PxGeometryType::eBOX)
                    {
                        return;
                    }

                    const physx::PxVec3 halfExtents = geometry.box().halfExtents;
                    scale = DSMath::Vector3(halfExtents.x * 2.0f, halfExtents.y * 2.0f, halfExtents.z * 2.0f);
                    break;
                }

                case Type::Sphere:
                {
                    if (geometry.getType() != physx::PxGeometryType::eSPHERE)
                    {
                        return;
                    }

                    const float radius = geometry.sphere().radius;
                    scale              = DSMath::Vector3(radius, radius, radius);
                    break;
                }

                case Type::Wheel:
                {
                    if (geometry.getType() != physx::PxGeometryType::eCUSTOM)
                    {
                        return;
                    }

                    const auto& custom = static_cast<const physx::PxCustomGeometry&>(geometry.any());

                    using Cylinder = physx::PxCustomGeometryExt::CylinderCallbacks;

                    // カスタム形状の中でも、円柱のコールバックであることを確認する。
                    if (!custom.callbacks || custom.getCustomType() != Cylinder::TYPE())
                    {
                        return;
                    }

                    const auto* cylinder = static_cast<const Cylinder*>(custom.callbacks);

                    // 今回のWheelColliderはX軸を車軸に使用する。
                    // DrawWireWheelの全幅1・半径1に、設定済みの寸法を反映する。
                    const float width  = cylinder->getHeight();
                    const float radius = cylinder->getRadius();

                    scale = DSMath::Vector3(width, radius, radius);
                    break;
                }

                default:
                    return;
            }

            const DSMath::Matrix world = DSMath::Matrix::CreateScale(scale)
                                         * DSMath::Matrix::CreateFromQuaternion(rotation)
                                         * DSMath::Matrix::CreateTranslation(position);

            // 無効中は灰色、トリガーは黄、通常のColliderは緑で表示する
            const DSMath::Color color = !IsActiveInHierarchy() ? DSMath::Color(0.5f, 0.5f, 0.5f, 1.0f)
                                        : m_isTrigger          ? DSMath::Color(1.0f, 0.85f, 0.0f, 1.0f)
                                                               : DSMath::Color(0.0f, 1.0f, 0.25f, 1.0f);

            System::Debug::DebugPrimitive::SetColor(color);
            System::Debug::DebugPrimitive::SetWorldMatrix(world.Transpose());

            switch (m_type)
            {
                case Type::Box:
                    System::Debug::DebugPrimitive::DrawWireBox(false);
                    break;

                case Type::Sphere:
                    System::Debug::DebugPrimitive::DrawWireSphere(false);
                    break;

                case Type::Wheel:
                    System::Debug::DebugPrimitive::DrawWireWheel(false);
                    break;

                default:
                    break;
            }
        }
#endif
    }  // namespace Component
}  // namespace Game
