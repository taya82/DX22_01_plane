//インクルード=================================================
#include "ModelObject.h"

#include <utility>

#include "Engine/Game/Component/MeshRenderer.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// トランスフォームを初期化し、モデルの描画に使うレンダラーを追加する
        /// </summary>
        void ModelObject::OnAwake()
        {
            GameObject::OnAwake();
            m_pMeshRenderer = AddModelRenderer();
        }

        /// <summary>
        /// コンポーネントの破棄前にレンダラーへの参照を解除する
        /// </summary>
        void ModelObject::OnDestroy()
        {
            m_pMeshRenderer.reset();
            GameObject::OnDestroy();
        }

        /// <summary>
        /// モデルを設定し、新しいモデルを使う派生クラスの初期化処理を呼ぶ
        /// </summary>
        /// <param name="mesh">ロード済みの描画用メッシュ</param>
        void ModelObject::SetModel(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh)
        {
            if (m_pMeshRenderer)
            {
                m_pMeshRenderer->SetMesh(std::move(mesh));
                OnModelChanged();
            }
        }

        /// <summary>
        /// 標準のメッシュレンダラーを追加する
        /// </summary>
        /// <returns>モデルの設定先となるレンダラー</returns>
        my::observer_ptr<Component::MeshRenderer> ModelObject::AddModelRenderer()
        {
            return AddComponent<Component::MeshRenderer>();
        }
    }  // namespace Object
}  // namespace Game
