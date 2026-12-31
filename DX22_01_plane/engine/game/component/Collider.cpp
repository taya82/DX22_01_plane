//インクルード=================================================
#include "Collider.h"

#include <PxPhysicsAPI.h>
#include <algorithm>
#include <cmath>

#include "Engine/Game/Object/GameObject.h"
#include "Engine/System/Physics/PhysXMathConversion.h"
#include "Rigidbody.h"
#include "Transform.h"

//API
#include "Engine/API/PhysicsManagerAPI.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>
    #include <mutex>
    #include <unordered_set>

    #include "Engine/Game/Core/RenderLayer.h"
    #include "Engine/System/Debug/Primitive.h"
    #include "Engine/System/Render/Pipeline.h"
    #include "Engine/System/Scene/Renderer.h"
    #include "Engine/System/UI/Renderer.h"
#endif

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
#ifdef _DEBUG
        namespace
        {
            constexpr const char* COLLIDER_DEBUG_FUNCTION_NAME = "Collider Debug";

            std::unordered_set<my::observer_ptr<Collider>> g_colliders;
            std::mutex g_collidersMutex;
            bool g_isColliderDebugDrawEnabled = false;
        }  // namespace
#endif

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        Collider::Collider(Game::Object::GameObject& owner, Type type, bool queryOnly) :
            Component(owner),
            m_type(type),
            m_queryOnly(queryOnly),
            m_isTrigger(false)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とマテリアルの生成
        /// </summary>
        void Collider::OnAwake()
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
        void Collider::OnDestroy()
        {
            Deactivation();
#ifdef _DEBUG
            UnregisterDebugDraw();
#endif

            DetachShape();
            m_pShape.reset();
            m_pMaterial.reset();
            Component::OnDestroy();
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
            return m_centerOffset;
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
        /// トリガーモードを設定する。判定専用コライダーは常に通常接触・トリガーを無効にする。
        /// </summary>
        void Collider::SetTrigger(bool isTrigger)
        {
            if (isTrigger && m_type == Type::Mesh)
            {
                return;  // 三角形地形はTriggerをサポートしない。
            }

            m_isTrigger = isTrigger && !m_queryOnly;
            if (m_pShape)
            {
                m_pShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
                m_pShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, false);
                if (!m_queryOnly && (m_type != Type::Mesh || IsActiveInHierarchy()))
                {
                    m_pShape->setFlag(m_isTrigger ? physx::PxShapeFlag::eTRIGGER_SHAPE : physx::PxShapeFlag::eSIMULATION_SHAPE, true);
                }
            }
        }

        /// <summary>
        /// コライダーの中心オフセットを設定する
        /// </summary>
        /// <param name="offset">コライダーの中心オフセット</param>
        void Collider::SetCenterOffset(const DirectX::SimpleMath::Vector3& offset)
        {
            if (!std::isfinite(offset.x) || !std::isfinite(offset.y) || !std::isfinite(offset.z))
            {
                return;
            }
            m_centerOffset = offset;  // Shape生成前の設定も保持する。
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
        /// 指定されたShapeに接触イベントの通知先を登録し、Rigidbodyにアタッチする。
        /// </summary>
        /// <param name="shape">アタッチする形状</param>
        /// <returns>アタッチに成功したかどうか</returns>
        bool Collider::AttachShape(physx::PxShape& shape)
        {
            if (!m_pRigidbody)
            {
                return false;
            }

            shape.userData = static_cast<System::Physics::IPhysicsEventReceiver*>(this);
            return m_pRigidbody->AttachShape(shape);
        }

        /// <summary>
        /// 保持しているShapeのイベント通知先を解除し、剛体から取り外す。
        /// </summary>
        void Collider::DetachShape()
        {
            if (!m_pShape)
            {
                return;
            }

            m_pShape->userData = nullptr;
            // 剛体が先に破棄されていれば、Shapeはすでに切り離されている。
            if (m_pShape->getActor() && m_pRigidbody)
            {
                m_pRigidbody->DetachShape(*m_pShape);
            }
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
            if (!std::isfinite(value.x) || value.x <= 0.0f || !std::isfinite(value.y) || value.y <= 0.0f || !std::isfinite(value.z)
                || value.z <= 0.0f)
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

#ifdef _DEBUG
        /// <summary>
        /// 最初のColliderで操作パネルとデバッグ描画を登録する。
        /// </summary>
        void Collider::RegisterDebugDraw()
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            if (g_colliders.emplace(this).second && g_colliders.size() == 1)
            {
                System::UI::RegisterPanel(COLLIDER_DEBUG_FUNCTION_NAME, DebugDrawMenu);
                System::Scene::RegisterDebugDraw(COLLIDER_DEBUG_FUNCTION_NAME, Core::ToRenderLayer(Core::Layer::WORLD_OBJECT).id, DebugDrawAll);
            }
        }

        /// <summary>
        /// 最後のColliderで操作パネルとデバッグ描画の登録を解除する。
        /// </summary>
        void Collider::UnregisterDebugDraw()
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            if (g_colliders.erase(this) > 0 && g_colliders.empty())
            {
                System::Scene::UnregisterDebugDraw(COLLIDER_DEBUG_FUNCTION_NAME);
                System::UI::UnregisterPanel(COLLIDER_DEBUG_FUNCTION_NAME);
            }
        }

        /// <summary>
        /// ImGuiで全Collider共通の描画スイッチを表示する。
        /// </summary>
        void Collider::DebugDrawMenu()
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            if (ImGui::Begin("Collider Debug"))
            {
                ImGui::Checkbox("Draw All Colliders", &g_isColliderDebugDrawEnabled);
                ImGui::Text("Collider Count: %zu", g_colliders.size());
            }
            ImGui::End();
        }

        /// <summary>
        /// 描画中のシーンに所属するColliderの形状を表示する。
        /// </summary>
        /// <param name="scene">描画中のシーン</param>
        void Collider::DebugDrawAll(const System::Scene::Scene& scene)
        {
            std::lock_guard<std::mutex> lock(g_collidersMutex);

            if (!g_isColliderDebugDrawEnabled)
            {
                return;
            }

            for (const auto collider : g_colliders)
            {
                if (collider && collider->GetScene().get() == &scene)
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
                    scale                           = DSMath::Vector3(halfExtents.x * 2.0f, halfExtents.y * 2.0f, halfExtents.z * 2.0f);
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

                case Type::CarBody:
                case Type::Wheel:
                {
                    if (geometry.getType() != physx::PxGeometryType::eCONVEXMESH)
                    {
                        return;
                    }

                    // 車体は実寸で生成し、車輪は基準の32角柱に幅と半径を掛ける。
                    const auto dimensions = geometry.convexMesh().scale.scale;
                    scale                 = DSMath::Vector3(dimensions.x, dimensions.y, dimensions.z);
                    break;
                }

                default:
                    return;
            }

            const DSMath::Matrix world =
                DSMath::Matrix::CreateScale(scale) * DSMath::Matrix::CreateFromQuaternion(rotation) * DSMath::Matrix::CreateTranslation(position);

            // 無効中は灰色、トリガーは黄、通常のColliderは緑で表示する
            const DSMath::Color color = !IsActiveInHierarchy() ? DSMath::Color(0.5f, 0.5f, 0.5f, 1.0f)
                                        : m_isTrigger          ? DSMath::Color(1.0f, 0.85f, 0.0f, 1.0f)
                                                               : DSMath::Color(0.0f, 1.0f, 0.25f, 1.0f);

            System::Debug::Primitive::SetColor(color);
            System::Debug::Primitive::SetWorldMatrix(world.Transpose());

            switch (m_type)
            {
                case Type::Box:
                    System::Debug::Primitive::DrawWireBox(false);
                    break;

                case Type::Sphere:
                    System::Debug::Primitive::DrawWireSphere(false);
                    break;

                case Type::Wheel:
                    System::Debug::Primitive::DrawWireWheel(false);
                    break;

                case Type::CarBody:
                {
                    const auto* mesh     = geometry.convexMesh().convexMesh;
                    const auto* vertices = mesh->getVertices();
                    const auto* indices  = mesh->getIndexBuffer();
                    for (physx::PxU32 i = 0; i < mesh->getNbPolygons(); ++i)
                    {
                        physx::PxHullPolygon polygon;
                        if (!mesh->getPolygonData(i, polygon))
                        {
                            continue;
                        }

                        // 隣接面では辺の向きが逆になるため、片側の面からだけ描画する。
                        const auto* face = indices + polygon.mIndexBase;
                        for (physx::PxU32 j = 0; j < polygon.mNbVerts; ++j)
                        {
                            const auto start = face[j];
                            const auto end   = face[(j + 1) % polygon.mNbVerts];
                            if (start < end)
                            {
                                System::Debug::Primitive::AddLine(System::Physics::ToVector3(vertices[start]),
                                                                  System::Physics::ToVector3(vertices[end]));
                            }
                        }
                    }

                    System::Render::SetDepthEnable(false);
                    System::Debug::Primitive::DrawLines();
                    System::Render::SetDepthEnable(true);
                    break;
                }

                default:
                    break;
            }
        }
#endif
    }  // namespace Component
}  // namespace Game
