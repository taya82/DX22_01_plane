#pragma once

#include "Camera.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// デフォルトカメラコンポーネント
        /// </summary>
        class PerspectiveCamera : public Camera
        {
            TYPE_INFO(PerspectiveCamera, &Camera::s_typeInfo);

        public:
            explicit PerspectiveCamera(Game::Object::GameObject& owner) :
                Camera(owner)
            {}

            void Adapt() override;

            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override
            {
                return m_frustum.Intersects(bounds);
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetFrustum() const -> const DirectX::BoundingFrustum&
            {
                return m_frustum;
            }

        protected:
            void OnAwake() override;

        private:
            // 定数バッファ用の構造体
            struct CameraBufferData
            {
                DirectX::SimpleMath::Vector3 position;
                BOOL dummy = FALSE;
            };

        private:
            // カリング用の視錐台
            DirectX::BoundingFrustum m_frustum;
        };
    }  // namespace Component
}  // namespace Game