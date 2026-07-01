#pragma once

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 型消去のための非テンプレート純粋仮想基底クラス
        /// </summary>
        class IMesh
        {
        public:
            virtual ~IMesh() = default;

            virtual void BindBuffer() const = 0;
        };
    }  // namespace Resources
}  // namespace Graphics