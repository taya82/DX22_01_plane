//インクルード=================================================
#include "Camera.h"

#include <cassert>

#include "engine/game/object/GameObject.h"
#include "engine/game/scene/GameScene.h"
#include "engine/system/scene/RenderRegistry.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Camera::Camera() :
            m_lookAt(DSMath::Vector3(0.0f, 0.0f, 1.0f))
        {}

        /// <summary>
        /// カメラをシーンから削除する
        /// </summary>
        Camera::~Camera()
        {
            System::Scene::RenderRegistry::UnregisterCamera(*this);
        }

        /// <summary>
        /// トランスフォームの取得とシーンへのカメラ登録
        /// </summary>
        void Camera::Initialize()
        {
            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();
                if (const auto scene = m_owner->GetScene())
                {
                    System::Scene::RenderRegistry::RegisterCamera(*scene, *this);
                }
            }
        }

        /// <summary>
        /// カメラをシーンから削除する
        /// </summary>
        void Camera::Finalize()
        {
            System::Scene::RenderRegistry::UnregisterCamera(*this);
            m_pTransform.reset();
        }

        /// <summary>
        /// 現在のカメラから次のカメラに切り替える
        /// </summary>
        /// <param name="currentCamera">現在のカメラ</param>
        /// <param name="nextCamera">次のカメラ</param>
        /// <returns>切り替えに成功した場合はtrue、それ以外はfalse</returns>
        bool Camera::Switch(my::observer_ptr<Camera> currentCamera, my::observer_ptr<Camera> nextCamera)
        {
            if (!nextCamera || !nextCamera->IsExistence())
            {
                return false;
            }
            const auto owner = nextCamera->GetOwner();
            if (!owner || !owner->IsExistence() || !owner->IsActive())
            {
                return false;
            }
            if (currentCamera && currentCamera.get() != nextCamera.get())
            {
                currentCamera->Deactivation();
            }
            nextCamera->Activation();
            return true;
        }

        /// <summary>
        /// 描画対象レイヤーを登録する
        /// </summary>
        /// <param name="layers">描画対象のレイヤー</param>
        void Camera::RegisterTargetLayers(std::initializer_list<Core::Layer> layers)
        {
            m_targetLayers.reset();
            for (const auto layer : layers)
            {
                const auto index = static_cast<size_t>(layer);
                assert(index < m_targetLayers.size() && "Invalid camera target layer");
                if (index < m_targetLayers.size())
                {
                    m_targetLayers.set(index);
                }
            }
        }

        /// <summary>
        /// 指定したレイヤーが描画対象かどうかを判定する
        /// </summary>
        /// <param name="layer">判定するレイヤー</param>
        /// <returns>描画対象であればtrue、それ以外はfalse</returns>
        bool Camera::IsTargetsLayer(Core::Layer layer) const
        {
            const auto index = static_cast<size_t>(layer);
            return index < m_targetLayers.size() && m_targetLayers.test(index);
        }

        /// <summary>
        /// カメラが描画可能かどうかを判定する
        /// </summary>
        /// <returns>描画可能であればtrue、それ以外はfalse</returns>
        bool Camera::IsRenderEnabled() const
        {
            return IsExistence() && IsActiveInHierarchy() && m_owner && m_owner->IsExistence() && m_owner->IsInScene();
        }

        /// <summary>
        /// 指定したレンダーレイヤーが描画対象かどうかを判定する
        /// </summary>
        /// <param name="layer">判定するレンダーレイヤー</param>
        /// <returns>描画対象であればtrue、それ以外はfalse</returns>
        bool Camera::IsTargetsRenderLayer(System::Scene::RenderLayerId layer) const
        {
            return layer < static_cast<System::Scene::RenderLayerId>(Core::Layer::LAYER_MAX)
                   && IsTargetsLayer(static_cast<Core::Layer>(layer));
        }
    }  // namespace Component
}  // namespace Game
