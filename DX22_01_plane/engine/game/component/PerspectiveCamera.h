#pragma once

#include <DirectXCollision.h>

#include "Camera.h"
#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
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
            static constexpr float DEFAULT_VERTICAL_FOV_DEG = 45.0f;

        public:
            explicit PerspectiveCamera(Game::Object::GameObject& owner) :
                Camera(owner)
            {}

            void Adapt() override;

            [[nodiscard]] bool Intersects(const Common::Math::Bounds& bounds) const override
            {
                return m_frustum.Intersects(bounds.ToBoundingBox());
            }

            [[nodiscard]] bool IsBloomEnabled() const override
            {
                return true;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetFrustum() const -> const DirectX::BoundingFrustum&
            {
                return m_frustum;
            }

            // --- セッター ---

            void SetVerticalFovDegrees(float degrees);

        protected:
            void OnAwake() override;

        private:
            // 定数バッファ用の構造体
            struct CameraBufferData
            {
                Common::Math::Vector3 position;
                BOOL dummy = FALSE;
            };

        private:
            float m_verticalFovDeg = DEFAULT_VERTICAL_FOV_DEG;

            // カリング用の視錐台
            DirectX::BoundingFrustum m_frustum;
        };
    }  // namespace Component
}  // namespace Game