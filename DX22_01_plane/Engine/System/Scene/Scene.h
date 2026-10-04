#pragma once

#include <my/observer_ptr.h>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "engine/common/TypeInfoMacro.h"

namespace System
{
    namespace Scene
    {
        class ISceneRender;

        /// <summary>
        /// <para>シーンの抽象基底クラス</para>
        /// <para>シーン名を保持し、初期化・更新・終了などの共通操作を定義する</para>
        /// </summary>
        class Scene
        {
            TYPE_INFO(Scene);

        public:
            using Name = std::string;

        public:
            explicit Scene(std::string_view name) :
                m_name(name)
            {}

            virtual ~Scene() = default;

            // 登録先のアドレスと非所有参照を安定させる。
            Scene(const Scene&)            = delete;
            Scene& operator=(const Scene&) = delete;
            Scene(Scene&&)                 = delete;
            Scene& operator=(Scene&&)      = delete;

            // 対象は破棄前に登録を解除すること。
            void Register(ISceneRender& target);
            void Unregister(ISceneRender& target);

            virtual void Initialize() = 0;
            virtual void Finalize()   = 0;

            virtual void FixedUpdate() = 0;
            virtual void Update()      = 0;
            virtual void LateUpdate()  = 0;

            virtual void Refresh() = 0;
            virtual void Resume()  = 0;

        public:
            /// --- ゲッター ---

            [[nodiscard]] const Name& GetName() const
            {
                return m_name;
            }

            // 一覧の要素は変更不可。登録・解除後は取得し直すこと。
            [[nodiscard]] std::span<const my::observer_ptr<ISceneRender>> GetRenderObjects() const
            {
                return m_renderObjects;
            }

        private:
            Name m_name;

            std::vector<my::observer_ptr<ISceneRender>> m_renderObjects;  // 描画への参加者一覧
        };
    }  // namespace Scene
}  // namespace System