#pragma once

namespace Common
{
    /// <summary>
    /// 非テンプレートのシングルトンインターフェースクラス
    /// </summary>
    class ISingleton
    {
    protected:
        virtual ~ISingleton() = default;

    public:
        virtual void Dispose() = 0;  // 後片付け用の純粋仮想関数
    };
}  // namespace Common