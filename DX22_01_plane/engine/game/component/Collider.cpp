//インクルード=================================================
#include "Collider.h"

#include <external/ImGui/imgui.h>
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

            std::unordered_set<Game::Component::Collider*> g_colliders;
            std::mutex g_collidersMutex;
            bool g_isColliderDebugDrawEnabled = false;
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Collider::Collider(Type type) :
            m_type(type)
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
            m_pxMaterial = API::Physics().CreateMaterial(0.5f, 0.5f, 0.5f);

#ifdef _DEBUG
            RegisterDebugDraw();
#endif
        }

        /// <summary>
        /// シェイプとマテリアルの後片付けの後片付け
        /// </summary>
        void Collider::Finalize()
        {
#ifdef _DEBUG
            UnregisterDebugDraw();
#endif

            // アクター（剛体）からShapeを取り外す
            if (m_pxShape)
            {
                m_pxShape->userData = nullptr;

                if (physx::PxRigidActor* actor = m_pxShape->getActor())
                {
                    actor->detachShape(*m_pxShape);
                }

                m_pxShape->release();
                m_pxShape = nullptr;
            }

            if (m_pxMaterial)
            {
                m_pxMaterial->release();
                m_pxMaterial = nullptr;
            }
        }

        /// <summary>
        /// コライダーが有効化されたときの処理
        /// </summary>
        void Collider::OnEnable()
        {
            if (m_pxShape)
            {
                // 物理演算とレイキャストの対象に復帰
                m_pxShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, !m_isTrigger);
                m_pxShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, m_isTrigger);
                m_pxShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, true);
            }
        }

        /// <summary>
        /// コライダーが無効化されたときの処理
        /// </summary>
        void Collider::OnDisable()
        {
            if (m_pxShape)
            {
                // 物理演算（衝突判定）から除外
                m_pxShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
                m_pxShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, false);
                // レイキャスト（Raycast）などのシーンクエリから除外
                m_pxShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, false);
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
        /// 生成済みの m_pxShape を Rigidbody のアクターにアタッチし、
        /// 形状が増えたことに伴う質量・慣性の再計算をRigidbodyに依頼する内部関数
        /// </summary>
        /// <returns>アタッチに成功したかどうか</returns>
        bool Collider::AttachShape()
        {
            if (!m_pRigidbody || !m_pxShape)
            {
                return false;
            }

            // 接触イベントの通知先を登録
            m_pxShape->userData = static_cast<System::Physics::IPhysicsEventReceiver*>(this);

            if (!m_pRigidbody->AttachShape(*m_pxShape))
            {
                return false;
            }

            return true;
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

            for (const Collider* collider : g_colliders)
            {
                if (collider)
                {
                    collider->DebugDraw();
                }
            }
        }

        /// <summary>
        /// PhysXが保持する形状と姿勢から、実際の当たり判定の位置にワイヤーを描画する。
        /// </summary>
        void Collider::DebugDraw() const
        {
            if (!m_pxShape)
            {
                return;
            }

            const physx::PxRigidActor* actor = m_pxShape->getActor();
            if (!actor)
            {
                return;
            }

            const physx::PxTransform pxPose = actor->getGlobalPose() * m_pxShape->getLocalPose();
            const DSMath::Vector3 position(pxPose.p.x, pxPose.p.y, pxPose.p.z);
            const DSMath::Quaternion rotation(pxPose.q.x, pxPose.q.y, pxPose.q.z, pxPose.q.w);
            const physx::PxGeometryHolder geometry = m_pxShape->getGeometry();

            DSMath::Vector3 scale;
            switch (geometry.getType())
            {
                case physx::PxGeometryType::eBOX:
                {
                    const physx::PxVec3 halfExtents = geometry.box().halfExtents;
                    scale = DSMath::Vector3(halfExtents.x * 2.0f, halfExtents.y * 2.0f, halfExtents.z * 2.0f);
                    break;
                }

                case physx::PxGeometryType::eSPHERE:
                {
                    const float radius = geometry.sphere().radius;
                    scale              = DSMath::Vector3(radius, radius, radius);
                    break;
                }

                default:
                    return;
            }

            const DSMath::Matrix world = DSMath::Matrix::CreateScale(scale)
                                         * DSMath::Matrix::CreateFromQuaternion(rotation)
                                         * DSMath::Matrix::CreateTranslation(position);

            // トリガーは黄、通常のColliderは緑、無効中は灰色で表示する
            const DSMath::Color color = !IsActiveInHierarchy() ? DSMath::Color(0.5f, 0.5f, 0.5f, 1.0f)
                                        : m_isTrigger          ? DSMath::Color(1.0f, 0.85f, 0.0f, 1.0f)
                                                               : DSMath::Color(0.0f, 1.0f, 0.25f, 1.0f);

            System::Debug::DebugPrimitive::SetColor(color);
            System::Debug::DebugPrimitive::SetWorldMatrix(world.Transpose());

            if (geometry.getType() == physx::PxGeometryType::eBOX)
            {
                System::Debug::DebugPrimitive::DrawWireBox(false);
            }
            else
            {
                System::Debug::DebugPrimitive::DrawWireSphere(false);
            }
        }
#endif
    }  // namespace Component
}  // namespace Game
