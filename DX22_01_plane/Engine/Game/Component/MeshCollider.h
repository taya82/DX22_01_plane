#pragma once

#include <memory>

#include "Collider.h"
#include "Engine/Common/Math/MathTypes.h"

namespace System
{
    namespace Physics
    {
        class CollisionMesh;
    }
}  // namespace System

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 三角形メッシュを用いた当たり判定を提供するコンポーネント
        /// </summary>
        class MeshCollider : public Collider
        {
            TYPE_INFO(MeshCollider, &Collider::s_typeInfo);

        public:
            explicit MeshCollider(Game::Object::GameObject& owner);

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetMesh() const -> std::shared_ptr<const System::Physics::CollisionMesh>
            {
                return m_mesh;
            }

            [[nodiscard]] auto GetScale() const -> Common::Math::Vector3
            {
                return m_scale;
            }

            // --- セッター ---

            void SetTrigger(bool isTrigger) override;

            // 失敗時は元の当たり判定を維持する。nullptrは受け付けない。
            [[nodiscard]] bool SetMesh(std::shared_ptr<const System::Physics::CollisionMesh> mesh);

            // 正のスケールのみ。TransformのScaleとは独立して設定する。
            [[nodiscard]] bool SetScale(const Common::Math::Vector3& scale);

        protected:
            void OnDestroy() override;

        private:
            // メッシュは複数Colliderで共有し、個別のShapeは基底Colliderが所有する。
            std::shared_ptr<const System::Physics::CollisionMesh> m_mesh;
            Common::Math::Vector3 m_scale {1.0f, 1.0f, 1.0f};

        private:
            void CalulateShapeGeometry() override;
        };
    }  // namespace Component
}  // namespace Game
