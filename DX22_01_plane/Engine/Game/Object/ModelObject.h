#pragma once

#include <memory>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics::Assets
{
    class MeshAsset;
}

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
    }

    namespace Object
    {
        /// <summary>
        /// モデルを描画するレンダラーを持つゲームオブジェクト
        /// </summary>
        class ModelObject : public GameObject
        {
            TYPE_INFO(ModelObject, &GameObject::s_typeInfo);

        public:
            using GameObject::GameObject;

        public:
            // --- ゲッター ---

            [[nodiscard]] my::observer_ptr<Component::MeshRenderer> GetModelRenderer() const
            {
                return m_pMeshRenderer;
            }

            // --- セッター ---

            void SetModel(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

            [[nodiscard]] virtual my::observer_ptr<Component::MeshRenderer> AddModelRenderer();

            /// <summary>
            /// モデルの設定後に、派生クラスがモデル固有の情報を更新する
            /// </summary>
            virtual void OnModelChanged() {}

        private:
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
        };
    }  // namespace Object
}  // namespace Game
