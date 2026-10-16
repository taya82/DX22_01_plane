//インクルード=================================================
#include "Softbody.h"

#include <algorithm>
#include <cmath>
#include <extensions/PxCudaHelpersExt.h>
#include <extensions/PxDeformableVolumeExt.h>
#include <extensions/PxRemeshingExt.h>
#include <limits>
#include <unordered_map>
#include <utility>

#include "Transform.h"
#include "engine/game/object/GameObject.h"

// API
#include "engine/api/PhysicsManagerAPI.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            /// <summary>
            /// 材質の値が有限で、設定可能な範囲に収まっているかを確認する
            /// </summary>
            /// <param name="young">ヤング率</param>
            /// <param name="poisson">ポアソン比</param>
            /// <param name="friction">摩擦係数</param>
            /// <returns>材質の値が有効な場合はtrue、それ以外はfalse</returns>
            bool ValidMaterial(float young, float poisson, float friction)
            {
                return std::isfinite(young) && young > 0.0f && std::isfinite(poisson) && poisson >= 0.0f
                       && poisson < 0.5f && std::isfinite(friction) && friction >= 0.0f;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="vertices">ローカル座標の頂点</param>
        /// <param name="indices">外向きの三角形を構成する頂点インデックス</param>
        /// <param name="settings">材質・密度・計算精度の設定</param>
        Softbody::Softbody(Game::Object::GameObject& owner, std::vector<DirectX::SimpleMath::Vector3> vertices,
                           std::vector<std::uint32_t> indices,
                           const SoftbodySettings& settings) :
            Component(owner),
            m_vertices(std::move(vertices)),
            m_indices(std::move(indices)),
            m_settings(settings)
        {}

        /// <summary>
        /// 残っている物理リソースを解放する
        /// </summary>
        Softbody::~Softbody()
        {
            ReleaseResources();
        }

        /// <summary>
        /// メッシュから変形物体を生成し、初期状態をGPUへ転送する
        /// </summary>
        void Softbody::OnAwake()
        {
            if (m_pActor)
            {
                return;
            }

            m_lastError.clear();

            physx::PxTransform pose;
            DirectX::SimpleMath::Vector3 scale;
            if (!ValidateInput() || !TryGetInitialTransform(pose, scale))
            {
                return;
            }

            // 途中で失敗した場合も、生成済みのリソースをまとめて解放する。
            if (!CreateMesh(scale) || !CreateActor() || !InitializeGpuData(pose))
            {
                ReleaseResources();
                return;
            }

            // 計算精度と速度の減衰を設定し、自己衝突の計算は無効にする。
            m_pActor->setSolverIterationCounts(m_settings.solverIterations);
            m_pActor->setLinearDamping(m_settings.linearDamping);
            m_pActor->setDeformableBodyFlag(physx::PxDeformableBodyFlag::eDISABLE_SELF_COLLISION, true);

            if (IsActiveInHierarchy())
            {
                OnEnable();
            }
        }

        /// <summary>
        /// シーンから外し、参照する側から順に物理リソースを解放する
        /// </summary>
        void Softbody::OnDestroy()
        {
            Deactivation();
            ReleaseResources();
            Component::OnDestroy();
        }

        void Softbody::ReleaseResources()
        {
            OnDisable();

            // アクターが保持する参照を解除してから、所有している各リソースを解放する。
            if (m_pActor)
            {
                m_pActor->release();
                m_pActor = nullptr;
            }
            if (m_pShape)
            {
                m_pShape->release();
                m_pShape = nullptr;
            }
            if (m_pMaterial)
            {
                m_pMaterial->release();
                m_pMaterial = nullptr;
            }
            if (m_pMesh)
            {
                m_pMesh->release();
                m_pMesh = nullptr;
            }
        }

        /// <summary>
        /// 現在の変形状態を維持したままシーンへ登録する
        /// </summary>
        void Softbody::OnEnable()
        {
            if (m_pActor && !API::Physics().AddActor(*m_pActor))
            {
                m_lastError = "Failed to add Softbody to the physics scene.";
            }
        }

        /// <summary>
        /// アクターを破棄せずにシーンから外し、シミュレーションを止める
        /// </summary>
        void Softbody::OnDisable()
        {
            if (m_pActor && m_pActor->getScene())
            {
                (void)API::Physics().RemoveActor(*m_pActor);
            }
        }

        /// <summary>
        /// 変形物体が初期化されているかを返す
        /// </summary>
        /// <returns>初期化されている場合はtrue、それ以外はfalse</returns>
        bool Softbody::IsReady() const
        {
            return m_pActor != nullptr;
        }

        /// <summary>
        /// アクターが物理シーンに登録されているかを返す
        /// </summary>
        bool Softbody::IsSimulating() const
        {
            return m_pActor && m_pActor->getScene();
        }

        /// <summary>
        /// 材質を更新する。不正な値では現在の設定を維持する
        /// </summary>
        /// <param name="youngsModulus">ヤング率 [Pa]</param>
        /// <param name="poissonsRatio">ポアソン比（0以上0.5未満）</param>
        /// <param name="dynamicFriction">動摩擦係数</param>
        /// <returns>設定を更新できた場合はtrue</returns>
        bool Softbody::SetMaterial(float youngsModulus, float poissonsRatio, float dynamicFriction)
        {
            if (!ValidMaterial(youngsModulus, poissonsRatio, dynamicFriction))
            {
                return false;
            }

            m_settings.youngsModulus   = youngsModulus;
            m_settings.poissonsRatio   = poissonsRatio;
            m_settings.dynamicFriction = dynamicFriction;

            if (m_pMaterial)
            {
                m_pMaterial->setYoungsModulus(youngsModulus);
                m_pMaterial->setPoissons(poissonsRatio);
                m_pMaterial->setDynamicFriction(dynamicFriction);

                if (IsSimulating())
                {
                    // 静止中の物体にも新しい材質を反映するため、起床させる。
                    m_pActor->setWakeCounter(0.4f);
                }
            }
            return true;
        }

        /// <summary>
        /// 衝突メッシュのワールド頂点をGPUから読み取る。物理更新の完了後に呼ぶ
        /// </summary>
        /// <param name="vertices">読み取り結果。入力メッシュとは頂点数・順序が異なる場合がある</param>
        /// <returns>読み取り成功時はtrue。失敗時は出力を変更しない</returns>
        bool Softbody::ReadWorldVertices(std::vector<DirectX::SimpleMath::Vector3>& vertices) const
        {
            if (!m_pActor)
            {
                return false;
            }

            // CUDAコンテキストをロックし、GPUからCPUへの転送完了を待つ。
            std::vector<physx::PxVec4> positions(m_pActor->getCollisionMesh()->getNbVertices());
            auto* cuda = m_pActor->getCudaContextManager();
            physx::PxScopedCudaLock lock(*cuda);

            const auto result =
                cuda->getCudaContext()->memcpyDtoH(positions.data(),
                                                   reinterpret_cast<CUdeviceptr>(m_pActor->getPositionInvMassBufferD()),
                                                   positions.size() * sizeof(physx::PxVec4));
            if (result != 0)
            {
                return false;
            }

            // 逆質量を除いたxyz成分だけを、Game側の頂点配列へ返す。
            vertices.clear();
            vertices.reserve(positions.size());

            for (const auto& p : positions)
            {
                vertices.emplace_back(p.x, p.y, p.z);
            }

            return true;
        }

        /// <summary>
        /// 利用環境を確認し、生成時の姿勢とスケールを取得する内部関数
        /// </summary>
        /// <param name="pose">生成時の姿勢を格納する変数</param>
        /// <param name="scale">生成時のスケールを格納する変数</param>
        /// <returns>取得に成功した場合はtrue、それ以外はfalse</returns>
        bool Softbody::TryGetInitialTransform(physx::PxTransform& pose, DirectX::SimpleMath::Vector3& scale)
        {
            if (!m_owner || !m_owner->GetTransform())
            {
                m_lastError = "Softbody requires an owner with Transform.";
                return false;
            }

            auto& physics = API::Physics();
            if (!physics.IsSoftbodySupported())
            {
                m_lastError = "Softbody requires OnAwake(true), a CUDA GPU, and the matching PhysX GPU runtime.";
                return false;
            }

            // スケールは頂点へ、位置と回転はGPUへ転送する初期状態へ適用する。
            const auto transform = m_owner->GetTransform();
            const auto position  = transform->GetPosition();
            const auto rotation  = transform->GetRotationQuaternion();
            scale                = transform->GetScale();
            pose                 = physx::PxTransform(physx::PxVec3(position.x, position.y, position.z),
                                      physx::PxQuat(rotation.x, rotation.y, rotation.z, rotation.w));
            if (!pose.isValid() || !std::isfinite(scale.x) || !std::isfinite(scale.y) || !std::isfinite(scale.z)
                || scale.x <= 0.0f || scale.y <= 0.0f || scale.z <= 0.0f)
            {
                m_lastError = "Softbody requires a valid pose and positive finite scale.";
                return false;
            }

            return true;
        }

        /// <summary>
        /// スケールを適用した表面を細分化し、物理用メッシュを生成する内部関数
        /// </summary>
        /// <param name="scale">適用するスケール</param>
        /// <returns>メッシュ生成に成功した場合はtrue、それ以外はfalse</returns>
        bool Softbody::CreateMesh(const DirectX::SimpleMath::Vector3& scale)
        {
            physx::PxArray<physx::PxVec3> vertices;
            vertices.reserve(static_cast<physx::PxU32>(m_vertices.size()));
            physx::PxBounds3 bounds = physx::PxBounds3::empty();
            for (const auto& v : m_vertices)
            {
                vertices.pushBack(physx::PxVec3(v.x * scale.x, v.y * scale.y, v.z * scale.z));
                if (!vertices.back().isFinite())
                {
                    m_lastError = "Scaled Softbody vertex is not finite.";
                    return false;
                }
                bounds.include(vertices.back());
            }

            // 粗い衝突面は変形後の接触を取りこぼすため、物理用メッシュだけを細分化する。
            physx::PxArray<physx::PxU32> triangles;
            for (const auto index : m_indices)
            {
                triangles.pushBack(index);
            }

            const float maxEdgeLength = m_settings.collisionMaxEdgeLength > 0.0f
                                            ? m_settings.collisionMaxEdgeLength
                                            : bounds.getDimensions().maxElement() / m_settings.meshResolution * 2.0f;
            if (!std::isfinite(maxEdgeLength) || maxEdgeLength <= 0.0f)
            {
                m_lastError = "Invalid Softbody collision mesh edge length.";
                return false;
            }

            // 極端に短い辺長の指定で、生成処理が際限なくメモリを使うことを防ぐ。
            constexpr physx::PxU32 MAX_COLLISION_TRIANGLES = 65536;
            physx::PxRemeshingExt::limitMaxEdgeLength(triangles,
                                                      vertices,
                                                      maxEdgeLength,
                                                      16,
                                                      nullptr,
                                                      MAX_COLLISION_TRIANGLES);
            if (triangles.size() / 3 >= MAX_COLLISION_TRIANGLES)
            {
                m_lastError =
                    "Softbody collision mesh is too dense. Increase collisionMaxEdgeLength or reduce meshResolution.";
                return false;
            }

            // 細分化した表面から、衝突用と変形計算用のメッシュを生成する。
            physx::PxSimpleTriangleMesh surface;
            surface.points.count     = static_cast<physx::PxU32>(vertices.size());
            surface.points.stride    = sizeof(physx::PxVec3);
            surface.points.data      = vertices.begin();
            surface.triangles.count  = triangles.size() / 3;
            surface.triangles.stride = 3 * sizeof(std::uint32_t);
            surface.triangles.data   = triangles.begin();

            m_pMesh.reset(API::Physics().CreateSoftbodyMesh(surface, m_settings.meshResolution));
            if (!m_pMesh)
            {
                m_lastError = "Failed to create Softbody mesh, material, or actor.";
                return false;
            }
            return true;
        }

        /// <summary>
        /// 材質とアクターを生成し、衝突形状と変形計算用メッシュを接続する内部関数
        /// </summary>
        bool Softbody::CreateActor()
        {
            auto& physics = API::Physics();

            m_pMaterial.reset(physics.CreateSoftbodyMaterial(m_settings.youngsModulus,
                                                             m_settings.poissonsRatio,
                                                             m_settings.dynamicFriction));
            m_pActor.reset(physics.CreateSoftbodyActor());
            if (!m_pMaterial || !m_pActor)
            {
                m_lastError = "Failed to create Softbody mesh, material, or actor.";
                return false;
            }

            // 衝突形状と変形計算用メッシュを、同じSoftbodyアクターへ接続する。
            const physx::PxTetrahedronMeshGeometry geometry(m_pMesh->getCollisionMesh());

            physx::PxDeformableVolumeMaterial* material = m_pMaterial.get();
            m_pShape.reset(PxGetPhysics().createShape(
                geometry,
                &material,
                1,
                true,
                physx::PxShapeFlag::eSIMULATION_SHAPE | physx::PxShapeFlag::eSCENE_QUERY_SHAPE));

            if (!m_pShape || !m_pActor->attachShape(*m_pShape)
                || !m_pActor->attachSimulationMesh(*m_pMesh->getSimulationMesh(),
                                                   *m_pMesh->getDeformableVolumeAuxData()))
            {
                m_lastError = "Failed to attach Softbody geometry.";
                return false;
            }

            return true;
        }

        /// <summary>
        /// 初期姿勢と質量を設定し、GPUへ転送する
        /// </summary>
        bool Softbody::InitializeGpuData(const physx::PxTransform& pose)
        {
            // GPU転送用のページ固定メモリをCPU側に確保する。PxVec4のwには逆質量が入る。
            auto* cuda                   = m_pActor->getCudaContextManager();
            physx::PxVec4* simPositions  = nullptr;
            physx::PxVec4* simVelocities = nullptr;
            physx::PxVec4* collPositions = nullptr;
            physx::PxVec4* restPositions = nullptr;
            physx::PxDeformableVolumeExt::allocateAndInitializeHostMirror(*m_pActor,
                                                                          cuda,
                                                                          simPositions,
                                                                          simVelocities,
                                                                          collPositions,
                                                                          restPositions);

            const bool allocated = simPositions && simVelocities && collPositions && restPositions;
            if (allocated)
            {
                // スケールは頂点に適用済みなので、ここでは位置と回転だけを反映する。
                physx::PxDeformableVolumeExt::transform(*m_pActor,
                                                        pose,
                                                        1.0f,
                                                        simPositions,
                                                        simVelocities,
                                                        collPositions,
                                                        restPositions);
                // 密度と体積から頂点の質量を求め、逆質量の最大比率を50に制限する。
                physx::PxDeformableVolumeExt::updateMass(*m_pActor, m_settings.density, 50.0f, simPositions);
                physx::PxDeformableVolumeExt::copyToDevice(*m_pActor,
                                                           physx::PxDeformableVolumeDataFlag::eALL,
                                                           simPositions,
                                                           simVelocities,
                                                           collPositions,
                                                           restPositions);
            }

            // 既定ストリームへの転送完了後、初期化用のCPUバッファを解放する。
            PX_EXT_PINNED_MEMORY_FREE(*cuda, simPositions);
            PX_EXT_PINNED_MEMORY_FREE(*cuda, simVelocities);
            PX_EXT_PINNED_MEMORY_FREE(*cuda, collPositions);
            PX_EXT_PINNED_MEMORY_FREE(*cuda, restPositions);
            if (!allocated)
            {
                m_lastError = "Failed to allocate Softbody initialization buffers.";
                return false;
            }

            return true;
        }

        /// <summary>
        /// 設定値・三角形・辺の接続を検査する内部関数
        /// </summary>
        /// <returns>事前検査を通過した場合はtrue</returns>
        bool Softbody::ValidateInput()
        {
            // PhysXへ渡す値の範囲と、メッシュ生成の分割数を確認する。
            const auto& s = m_settings;

            if (!ValidMaterial(s.youngsModulus, s.poissonsRatio, s.dynamicFriction) || !std::isfinite(s.density)
                || s.density <= 0.0f || !std::isfinite(s.linearDamping) || s.linearDamping < 0.0f
                || s.solverIterations == 0 || s.solverIterations > 255 || s.meshResolution == 0
                || s.meshResolution > 128 || !std::isfinite(s.collisionMaxEdgeLength)
                || s.collisionMaxEdgeLength < 0.0f)
            {
                m_lastError = "Invalid Softbody settings.";
                return false;
            }

            // 閉じた立体に必要な最小要素数と、PhysXのインデックスの上限を確認する。
            if (m_vertices.size() < 4 || m_vertices.size() > (std::numeric_limits<std::uint32_t>::max)()
                || m_indices.size() < 12 || m_indices.size() % 3 != 0
                || m_indices.size() / 3 > (std::numeric_limits<std::uint32_t>::max)())
            {
                m_lastError = "Softbody requires a closed triangle mesh.";
                return false;
            }

            for (const auto& vertex : m_vertices)
            {
                if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) || !std::isfinite(vertex.z))
                {
                    m_lastError = "Softbody vertices must be finite.";
                    return false;
                }
            }

            // 各辺が逆向きに2回ずつ現れることを確認し、穴や不整合な接続を検出する。
            struct Edge
            {
                unsigned count = 0;
                int direction  = 0;
            };

            std::unordered_map<std::uint64_t, Edge> edges;
            for (std::size_t i = 0; i < m_indices.size(); i += 3)
            {
                // 範囲外のインデックスと、面積がほぼ0の三角形を除外する。
                const auto a = m_indices[i], b = m_indices[i + 1], c = m_indices[i + 2];
                if (a >= m_vertices.size() || b >= m_vertices.size() || c >= m_vertices.size() || a == b || b == c
                    || c == a
                    || (m_vertices[b] - m_vertices[a]).Cross(m_vertices[c] - m_vertices[a]).LengthSquared() <= 1.e-12f)
                {
                    m_lastError = "Invalid or degenerate Softbody triangle.";
                    return false;
                }

                for (unsigned j = 0; j < 3; ++j)
                {
                    const auto from = m_indices[i + j], to = m_indices[i + (j + 1) % 3];
                    // 両端のインデックスを小さい順でまとめ、辺の向きは別に集計する。
                    const std::uint64_t key = (std::uint64_t((std::min)(from, to)) << 32) | (std::max)(from, to);
                    auto& edge              = edges[key];
                    ++edge.count;
                    edge.direction += from < to ? 1 : -1;
                }
            }

            for (const auto& [key, edge] : edges)
            {
                if (edge.count != 2 || edge.direction != 0)
                {
                    m_lastError = "Softbody mesh must be closed with consistent triangle winding.";
                    return false;
                }
            }
            return true;
        }
    }  // namespace Component
}  // namespace Game
