#pragma once

#include <SimpleMath.h>
#include <cstdint>
#include <foundation/PxTransform.h>
#include <string>
#include <vector>

#include "Component.h"
#include "engine/system/physics/PxUniquePtr.h"

namespace physx
{
    class PxDeformableVolume;
    class PxDeformableVolumeMesh;
    class PxDeformableVolumeMaterial;
    class PxShape;
}  // namespace physx

namespace Game
{
    namespace Component
    {
        struct SoftbodySettings
        {
            float youngsModulus            = 100000.0f;  // ヤング率 [Pa]。大きいほど硬い。
            float poissonsRatio            = 0.45f;      // 体積の保ちやすさ。0以上0.5未満。
            float dynamicFriction          = 0.7f;
            float density                  = 1000.0f;  // 密度 [kg/m^3]。
            float linearDamping            = 0.05f;    // 頂点速度の減衰。
            std::uint32_t solverIterations = 16;
            std::uint32_t meshResolution   = 8;  // 最長軸方向のシミュレーション用分割数。
            // 衝突面の最大辺長 [m]。0なら生成時の最長軸寸法 / meshResolution * 2で自動分割する。
            float collisionMaxEdgeLength = 0.0f;
        };

        /// <summary>
        /// 閉じた三角形メッシュをPhysXで変形・衝突させるコンポーネント。
        /// PhysicsManager::OnAwake(true)と対応するGPUランタイムが必要。
        /// Transformは生成時に読み取り、シミュレーション中は書き換えない。
        /// </summary>
        class Softbody : public Component
        {
            TYPE_INFO(Softbody, &Component::s_typeInfo);

        public:
            // 頂点はオブジェクトのローカル座標。三角形は外向きの頂点順で指定する。
            Softbody(Game::Object::GameObject& owner,
                     std::vector<DirectX::SimpleMath::Vector3> vertices,
                     std::vector<std::uint32_t> indices,
                     const SoftbodySettings& settings = {});
            ~Softbody() override;

            [[nodiscard]] bool IsReady() const;

            [[nodiscard]] bool IsSimulating() const;

            // 物理更新の完了後に呼ぶ。必要なときだけGPUから衝突メッシュの頂点を取得する。
            // 頂点数・順序は入力メッシュと同一とは限らない。
            [[nodiscard]] bool ReadWorldVertices(std::vector<DirectX::SimpleMath::Vector3>& vertices) const;

        public:
            // --- ゲッター ---

            [[nodiscard]] const std::string& GetLastError() const
            {
                return m_lastError;
            }
            [[nodiscard]] const SoftbodySettings& GetSettings() const
            {
                return m_settings;
            }

            // --- セッター ---

            // 材質のみを変更する。密度とメッシュ分割数は生成時に指定する。
            [[nodiscard]] bool SetMaterial(float youngsModulus, float poissonsRatio, float dynamicFriction);

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::vector<DirectX::SimpleMath::Vector3> m_vertices;
            std::vector<std::uint32_t> m_indices;

            SoftbodySettings m_settings;
            std::string m_lastError;

            System::Physics::PxUniquePtr<physx::PxDeformableVolume> m_pActor;
            System::Physics::PxUniquePtr<physx::PxDeformableVolumeMesh> m_pMesh;
            System::Physics::PxUniquePtr<physx::PxDeformableVolumeMaterial> m_pMaterial;
            System::Physics::PxUniquePtr<physx::PxShape> m_pShape;

        private:
            [[nodiscard]] bool ValidateInput();
            [[nodiscard]] bool TryGetInitialTransform(physx::PxTransform& pose, DirectX::SimpleMath::Vector3& scale);
            [[nodiscard]] bool CreateMesh(const DirectX::SimpleMath::Vector3& scale);
            [[nodiscard]] bool CreateActor();
            [[nodiscard]] bool InitializeGpuData(const physx::PxTransform& pose);

        private:
            void ReleaseResources();
        };
    }  // namespace Component
}  // namespace Game
