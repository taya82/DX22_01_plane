//インクルード=================================================
#include "Camera.h"
#include "Transform.h"

#include <cassert>

#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        Camera::Camera(Game::Object::GameObject& owner) :
            Component(owner),
            System::Scene::RenderCamera(Component::GetScene()),
            m_lookAt(DSMath::Vector3(0.0f, 0.0f, 1.0f))
        {}

        /// <summary>
        /// トランスフォームの取得
        /// </summary>
        void Camera::OnAwake()
        {
            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();
            }
        }

        /// <summary>
        /// 描画に使用する参照を解除する
        /// </summary>
        void Camera::OnDestroy()
        {
            Deactivation();
            m_pTransform.reset();
            Component::OnDestroy();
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
            return m_pTransform && IsExistence() && IsActiveInHierarchy() && m_owner && m_owner->IsExistence() && m_owner->IsInScene();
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
        /// シャドウフォーカスの計算
        /// </summary>
        /// <returns>計算されたシャドウフォーカスの位置</returns>
        DSMath::Vector3 Camera::CalculateShadowFocus() const
        {
            if (!m_pTransform)
            {
                return m_lookAt;
            }

            const auto position = m_pTransform->GetPosition();
            auto offset         = m_lookAt - position;

            // シャドウフォーカスの位置がカメラから遠すぎる場合は、最大距離を制限する
            if (offset.LengthSquared() > 400.0f)
            {
                offset.Normalize();
                offset *= 20.0f;
            }

            return position + offset;
        }
    }  // namespace Component
}  // namespace Game
