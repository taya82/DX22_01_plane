#pragma once

#include <string>
#include <string_view>

#include "engine/common/TypeInfoMacro.h"

namespace System
{
    namespace Scene
    {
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

            virtual void Initialize() = 0;
            virtual void Finalize()   = 0;

            virtual void FixedUpdate() = 0;
            virtual void Update()      = 0;
            virtual void LateUpdate()  = 0;

            virtual void Draw() = 0;

            virtual void Refresh() = 0;
            virtual void Resume()  = 0;

        public:
            /// --- ゲッター ---

            [[nodiscard]] const Name& GetName() const
            {
                return m_name;
            }

        private:
            Name m_name;
        };
    }  // namespace Scene
}  // namespace System